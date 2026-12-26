*This project has been created as part of the 42 curriculum by tsito.*

<h1 align="center">Codexion</h1>

<p align="center">
  <strong>Fair dongle sharing for a table of compiling coders</strong>
  <br>
  One thread per coder, one mutex per dongle, and no burnout when the parameters allow it.
</p>

<p align="center">
  <img alt="42 cursus" src="https://img.shields.io/badge/42-cursus-000000?logo=42&logoColor=white">
  <img alt="C" src="https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white">
  <img alt="POSIX threads" src="https://img.shields.io/badge/threads-POSIX-4C9A2A">
  <img alt="Norminette" src="https://img.shields.io/badge/norminette-passing-2A6DB2">
</p>

<p align="center">
  <a href="#description">Description</a> •
  <a href="#instructions">Instructions</a> •
  <a href="#example">Example</a> •
  <a href="#design-both-dongles-or-none">Design</a> •
  <a href="#blocking-cases-handled">Blocking cases</a> •
  <a href="#thread-synchronization-mechanisms">Synchronization</a> •
  <a href="#testing">Testing</a> •
  <a href="#japanese">Japanese</a>
</p>

## Description

Codexion is a 42 project about threads and shared resources. `N` coders sit
at a round table, with one USB dongle between each pair of neighbors. Each
coder repeats compile, debug, refactor, and compiling needs both adjacent
dongles. A coder burns out if they do not start compiling within
`time_to_burnout` ms of their last compile start (or of the simulation start).

Each coder is a thread. The scheduler decides who gets a contested dongle:
`fifo` by queue order, `edf` by earliest burnout deadline. A returned dongle is
unavailable for `dongle_cooldown` ms. A monitor thread stops the simulation on
a burnout, or once every coder has compiled enough times.

## Instructions

Requirements: `cc` and `make`.

~~~sh
make                                            # build ./codexion
./codexion 4 410 200 100 100 5 0 edf            # run a simulation
~~~

All arguments are mandatory:

~~~sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
~~~

| Argument | Unit | Meaning |
| --- | --- | --- |
| `number_of_coders` | | Number of coders and dongles |
| `time_to_burnout` | ms | Max time between two compile starts |
| `time_to_compile` | ms | Compile time, holding two dongles |
| `time_to_debug` | ms | Debug time |
| `time_to_refactor` | ms | Refactor time |
| `number_of_compiles_required` | | Stop when every coder has compiled this many times |
| `dongle_cooldown` | ms | Time a returned dongle stays unavailable |
| `scheduler` | | `fifo`: first in the queue first. `edf`: earliest deadline (`last_compile + time_to_burnout`) first |

Numbers are digits only, from 0 to `INT_MAX` (`number_of_coders` from 1).
Invalid input prints a usage message and exits with status 1.

Makefile rules:

~~~sh
make          # build ./codexion (objects go to .out/)
make clean    # remove the object files
make fclean   # remove the object files and ./codexion
make re       # rebuild from scratch
~~~

## Example

~~~sh
./codexion 4 410 200 100 100 1 0 fifo
~~~

Each line is `timestamp_in_ms coder_number message`, counted from the start.

~~~text
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling
0 3 has taken a dongle
0 3 has taken a dongle
0 3 is compiling
200 3 is debugging
200 1 is debugging
200 2 has taken a dongle
200 2 has taken a dongle
200 2 is compiling
200 4 has taken a dongle
200 4 has taken a dongle
200 4 is compiling
300 1 is refactoring
300 3 is refactoring
400 4 is debugging
400 2 is debugging
400 1 has taken a dongle
400 1 has taken a dongle
400 1 is compiling
400 3 has taken a dongle
400 3 has taken a dongle
400 3 is compiling
~~~

Coders 1 and 3 share no dongle, so they compile together, then 2 and 4 do.
Every coder starts again within 410 ms. A compile counts when it ends, so the
run stops at 400, when 2 and 4 finish their first compile.

## Design: both dongles or none

A coder never holds one dongle while waiting for the other. They take both at
once, or none.

**1. Requests and priorities**

Each dongle has a waiting queue, a binary min-heap. Only two coders share a
dongle, so it holds at most two requests. A waiting coder pushes one request
into the queues of both their dongles.

| Scheduler | Priority of a request (smaller is served first) |
| --- | --- |
| `fifo` | Time the coder joined the queue |
| `edf` | `last_compile + time_to_burnout`, where `last_compile` is the start of the previous compile |

**2. When a dongle is ready**

Coder `c` can take a dongle when it is not in use, `c` is at the top of its
queue, and its cooldown has passed. If both dongles are ready, `c` leaves both
queues, marks them in use, and compiles. Otherwise `c` sleeps until a dongle
changes, then checks again.

~~~mermaid
flowchart TD
    A["Lock first,<br/>then second"] --> B["Push the request<br/>into both queues"]
    B --> C{"Stopped?"}
    C -- Yes --> G["Unlock and stop"]
    C -- No --> D{"Both dongles<br/>ready?"}
    D -- Yes --> E["Leave both<br/>queues, mark<br/>both dongles<br/>in use"]
    E --> F["Unlock and<br/>compile"]
    D -- No --> W["Sleep on the<br/>dongle that<br/>is not ready"]
    W --> C
~~~

**3. Ties**

Priorities can be equal, for example at the start under `edf`, where every
deadline is `start + time_to_burnout`. The subject asks for a deterministic
tie-break, so equal requests are ordered:

1. odd numbers (1, 3, 5, ...) first,
2. then the smaller number.

With only "smaller number first", coder 2 would block coder 3 at the start,
although 3 does not compete with 1. With odd numbers first, 1 and 3 compile
together. The winner requests again with a later priority, so the loser goes
next.

**4. Delayed start for even numbers**

A tie-break only compares requests already in the same queue. The OS decides
which thread starts first, so an even-numbered coder can take the dongles
before an odd neighbor. With `6 410 200 100 100 10 0`, this caused a burnout in
6 of 10 runs under both schedulers.

So even-numbered coders wait `time_to_compile / 2` before their first request.
Odd-numbered coders queue first, and even-numbered coders queue before those
compiles end. This costs no time, since even-numbered coders cannot compile
before their neighbors finish anyway.

**5. One coder**

There is only one dongle, so compiling is impossible. The coder takes it, logs
once, and waits for the monitor to report the burnout.

### Decisions not fixed by the subject

The subject does not say what to do in these cases, so this program does the
following.

| Case | What the program does | Why |
| --- | --- | --- |
| `number_of_coders` is 0 | Prints the usage message and exits with status 1 | There is no simulation without coders |
| `time_to_burnout` is 0 | Prints `burned out` at the monitor's first check | `now - last_compile >= 0` is true at once |
| `number_of_compiles_required` is 0 | Stops at the monitor's first check. A few dongle logs may appear before it | Every coder has already compiled 0 times |
| `time_to_compile`, `time_to_debug`, `time_to_refactor` or `dongle_cooldown` is 0 | Accepted. That step takes no time | Waiting 0 ms breaks nothing |
| When a compile is counted | When the compile ends and the dongles are returned. Not counted after the stop | Only finished compiles count |
| Equal priorities | Odd-numbered coder first, then the smaller number | The subject asks for a deterministic `edf`. See "3. Ties" |
| Start of the simulation | Even-numbered coders wait `time_to_compile / 2` before their first request | Keeps them from taking dongles before their odd neighbors. See "4. Delayed start" |
| One coder | Takes the only dongle and burns out at `time_to_burnout` | Compiling needs two dongles. See "5. One coder" |

## Blocking cases handled

Each concurrency issue this program handles is described in two parts: what
could go wrong, and how the program prevents it.

### Deadlock and Coffman's conditions

A deadlock happens only when all four of the following conditions (Coffman's
conditions) hold at once:

1. Mutual exclusion: a resource can be used by only one thread at a time.
2. Hold and wait: a thread holds one resource while it waits for another.
3. No preemption: a resource cannot be taken away from the thread holding it.
4. Circular wait: the waits form a cycle, such as A waiting for B while B
   waits for A.

Breaking any one of them is enough. This program breaks one condition for the
dongles and another one for the mutexes.

- For the dongles, it breaks "hold and wait". A coder takes both dongles at
  once, or none. They never hold one dongle while waiting for the other. They
  hold the dongles only while compiling, and compiling always ends after
  `time_to_compile`.
- For the mutexes, it breaks "circular wait". Every thread locks mutexes in
  the same fixed order (see [Lock order](#lock-order)), so the waits can never
  form a cycle.

### Starvation

Starvation means a coder never gets the dongles while others keep taking them.

Let `P` be the waiting coder with the smallest priority. `P` is at the top of
the queue of both dongles they need, so `P` waits in only two cases:

- A neighbor is using the dongle. It comes back when the compile ends.
- The dongle is in cooldown. It becomes usable after `dongle_cooldown`.

A coder who requests later cannot pass `P` unless their priority is smaller
than `P`'s. Under `edf`, the coder with the nearest deadline is never passed by
a coder with a later deadline.

`fifo` serves coders in request order without looking at deadlines, so a
coder can burn out when the values leave little slack. The subject requires
no burnout only for `edf` with feasible values.

### Cooldown handling

Each dongle keeps `available_at`, the time when its cooldown ends.
A coder who only waits for the cooldown sleeps in `pthread_cond_timedwait`
until `available_at`. They wake up at that time by themselves, even if no
other thread signals.

### Precise burnout detection

`last_compile` is set to the current time each time a compile starts.
About every millisecond, the monitor checks every coder. As soon as
`now - last_compile >= time_to_burnout` holds for a coder, it prints
`burned out`.
Setting `is_stopped` and printing `burned out` happen one after the other
while the monitor holds `log_mtx`, so no other log line can appear after
`burned out`.
For example, with one coder and a `time_to_burnout` of 800, `burned out`
appears at 800 or 801.

### Log serialization

Every log line is printed while holding `log_mtx`. Before printing, the
thread checks `is_stopped` under the same `log_mtx`.
So two messages never mix on one line, and nothing is printed after the stop.

### Lost wake-up

**What could go wrong**: after a coder sees that the dongle cannot be taken
yet, and before they actually go to sleep, a neighbor may return the dongle
and signal. A signal reaches only threads that are already asleep. The coder
would miss it and keep sleeping even though the dongle is free.

**How it is prevented**: the coder holds `d->mtx` from the check until they
go to sleep. `pthread_cond_wait` releases `d->mtx` at the same moment the
coder goes to sleep. The neighbor must hold `d->mtx` to return the dongle and
signal. So the signal always comes after the coder is asleep, and it cannot
be lost.

Being woken up does not mean the dongle can be taken. A thread can wake up for
no reason (a spurious wake-up), and another coder woken at the same time may
take the dongle first. So a coder always checks again after waking up.

### Uneven start

**What could go wrong**: the OS decides when a thread created with
`pthread_create` starts running. A thread that starts before `start` and
`last_compile` are set would read values that are not ready yet.

**How it is prevented**: `main` holds `log_mtx` while it creates every thread,
and releases it only after writing `start` and every coder's `last_compile`.
Coders and the monitor first try to lock `log_mtx` when they start. So no one
can go further until the start time is set.

Also, even-numbered coders wait `time_to_compile / 2` before their first
request. This way, an even-numbered coder never takes the dongles before
their odd-numbered neighbors (see "4. Delayed start for even numbers").

### Waking threads at the stop

**What could go wrong**: when the simulation stops, a coder asleep while
waiting for a dongle would never be woken up. `pthread_join` would never
return, and the program would never end.

**How it is prevented**: on stop, the monitor calls `pthread_cond_broadcast`
on every dongle's `cond`. Every coder waiting for a dongle wakes up, sees
`is_stopped`, and leaves.
Compile, debug and refactor wait in `sleep_ms`. `sleep_ms` sleeps 0.5 ms at a
time and checks `is_stopped` each time. If it is set, `sleep_ms` returns at
once.

### One coder

**What could go wrong**: with one coder, there is only one dongle. Their left
and right dongles are the same one, so the usual code for taking two dongles
would lock the same mutex twice, and the coder would wait for themselves
forever.

**How it is prevented**: the coder logs one taken dongle and waits
`time_to_burnout` in `sleep_ms`. They never wait on a mutex or a condition
variable, so they leave right after the monitor prints `burned out`.

### Setup failures

**What could go wrong**: if only some of the coder threads can be created,
starting anyway would run the simulation with only those coders. The missing
coders never compile, so a `burned out` would be printed for a coder who never
ran.

**How it is prevented**: if any coder thread cannot be created, `is_stopped`
is set before the start. The created threads stop right after they start, so
`main` joins them with `pthread_join` and exits with status 1.

If memory, a mutex or a condition variable cannot be set up, everything
created so far is destroyed and freed, and the program exits with status 1.

## Thread synchronization mechanisms

### Primitives used

The program uses only `pthread_mutex_t` and `pthread_cond_t`, and no custom
event type. The stop event is the `is_stopped` flag plus a broadcast on every
dongle's `cond`.

| Primitive | Where | Role |
| --- | --- | --- |
| `pthread_mutex_t mtx` | one per dongle | Guards that dongle's `in_use`, `available_at` and waiting queue |
| `pthread_cond_t cond` | one per dongle | Coders waiting for that dongle sleep on it |
| `pthread_mutex_t progress_mtx` | one | Guards `last_compile` and `compile_count` of every coder |
| `pthread_mutex_t log_mtx` | one | Guards standard output, `is_stopped` and `start` |

### Lock order

Every thread locks in this order:

1. the mutex of `first`, the dongle with the smaller index,
2. the mutex of `second`, the other dongle,
3. `progress_mtx` or `log_mtx`, never both at once.

Nothing locks in reverse. For example, the monitor releases `log_mtx` before it
locks the dongle mutexes to wake the coders.

### Dongles

Taking: the coder locks `first` and `second`, pushes a request into both
queues, and checks both dongles. If both are ready, the coder removes the
request, sets both `in_use`, and unlocks.

Returning: the coder locks `first` and `second`, clears `in_use`, sets
`available_at`, broadcasts on both `cond`, and unlocks.

Waiting: a condition variable works with one mutex, so one wait watches one
dongle. A coder who cannot compile:

1. picks the dongle `d` that is not ready (`first` if neither is),
2. unlocks the other dongle, so its other neighbor can use it,
3. waits on `d->cond`, which releases `d->mtx` while sleeping,
4. on waking, unlocks `d->mtx`, locks `first` then `second`, and checks again.

Step 4 keeps the lock order: if `d` is `second`, locking `first` while holding
it would reverse the order.

### Logging

`log_print` locks `log_mtx`, prints `timestamp coder_number message` only if
`is_stopped` is not set, and unlocks. The `burned out` line is printed by the
monitor under the same lock, right after it sets `is_stopped`.

### Monitor state and communication with coders

Coders and the monitor never call each other. They share state under mutexes.

| Direction | Data | How |
| --- | --- | --- |
| Coders to monitor | `last_compile`, `compile_count` | Coders write them under `progress_mtx`. The monitor reads them under it |
| Monitor to coders | `is_stopped` | The monitor sets it under `log_mtx` and broadcasts on every dongle. Coders read it under `log_mtx` in their loop, in `sleep_ms`, after each wait for dongles, and before each log |

### Examples of race conditions prevented

| Shared data | Without protection | Prevention |
| --- | --- | --- |
| A dongle's `in_use` | Coders A and B both see `in_use == 0` at the same time and both take the dongle | `in_use` is read and written only under that dongle's `mtx`, so only the coder who locks it first can take it |
| `last_compile` | The monitor reads it while a coder writes it, and judges a burnout wrongly | Both sides hold `progress_mtx` |
| Standard output | Another coder's log appears after `burned out` | Setting `is_stopped` and printing both happen under `log_mtx` |
| `start` | A coder computes a timestamp before `main` sets `start` | `main` holds `log_mtx` until `start` is set, and coders lock `log_mtx` first |

## Testing

Each input ran 10 times per scheduler. The table counts the runs that ended
with `burned out`.

| Input | `fifo` | `edf` |
| --- | ---: | ---: |
| `2 410 200 100 100 5 0` | 0 | 0 |
| `3 620 200 100 100 10 0` | 0 | 0 |
| `5 620 200 100 100 10 0` | 0 | 0 |
| `7 620 200 100 100 10 0` | 0 | 0 |
| `5 800 200 100 100 5 10` (cooldown 10) | 0 | 0 |
| `6 410 200 100 100 10 0` | 0 | 0 |
| `6 430 200 100 100 10 0` | 0 | 0 |
| `199 620 200 100 100 5 0` | 0 | 0 |
| `200 410 200 100 100 5 0` | 0 | 0 |
| `200 800 200 200 200 5 0` | 0 | 0 |
| `4 310 200 100 100 5 0` (infeasible) | 10 | 10 |

Other checks:

- `-fsanitize=thread` on 7 inputs (1, 2, 4, 5, 6 and 50 coders, with and
  without cooldown): no warnings.
- `leaks --atExit` on 3 inputs: 0 leaks.
- Invalid arguments (0 coders, an unknown scheduler, a negative number, a
  sign, a value above `INT_MAX`): usage message and exit status 1.

## Project structure

~~~text
.
├── Makefile
├── codexion.h   # structures and prototypes
├── main.c       # entry point
├── parse.c      # argument validation
├── init.c       # allocation and initialization
├── sim.c        # starting, stopping and joining the threads
├── coder.c      # the compile, debug, refactor cycle
├── dongle.c     # taking and returning two dongles
├── heap.c       # waiting queue (binary min-heap)
├── monitor.c    # burnout and completion checks
├── log.c        # serialized output
├── time.c       # now_ms and sleep_ms
└── cleanup.c    # destroying mutexes and freeing memory
~~~

## Resources

- POSIX threads:
  [pthread_mutex_lock](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html),
  [pthread_cond_wait](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3p.html),
  [pthread_cond_broadcast](https://man7.org/linux/man-pages/man3/pthread_cond_broadcast.3p.html)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/),
  chapters on locks, condition variables and concurrency bugs
- [Dining philosophers problem](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
- [Deadlock and Coffman conditions](https://en.wikipedia.org/wiki/Deadlock_(computer_science))
- [Earliest deadline first scheduling](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Binary heap](https://en.wikipedia.org/wiki/Binary_heap)

### AI usage

AI was used in these parts of the project:

| Part | How AI was used |
| --- | --- |
| Reading the subject | Clarifying the requirements, such as the tie-break rule and liveness under `edf` |
| Design support | Discussing how to take two dongles without deadlock, the tie-break rule, the delayed start, and one mutex per dongle |
| Code review | Reviewing the code written by the author and pointing out bugs and Norm errors |
| Testing | Writing shell loops for repeated runs, `-fsanitize=thread` and `leaks` |
| `README.md` | Proofreading and generating the English translation |

All AI output was checked against the subject, `norminette`,
`-fsanitize=thread`, `leaks`, and repeated runs of the inputs above. The author
is responsible for understanding, explaining, and maintaining all submitted
code.

---

## Japanese

<details>
<summary><strong>open</strong></summary>

## Description

Codexionはスレッドと共有資源を扱う42cursusの課題である。
`N`人のコーダーが円いテーブルに座り、隣どうしの間にUSBドングルが1個ずつある。
コーダーはcompile、debug、refactorを繰り返し、compileには両隣のドングル2個が要る。
前回のcompileを始めてから（または開始から）`time_to_burnout`ミリ秒以内に次を始められないと、burn outする。

コーダーは1人1スレッドで動く。
取り合いになったドングルは、schedulerで渡す相手を決める。
`fifo`は列に並んだ順、`edf`はburn outの締め切りが早い順である。
返されたドングルは`dongle_cooldown`ミリ秒のあいだ使えない。
モニター用のスレッドは、burn outしたときか全員が決められた回数compileしたときにシミュレーションを止める。

## Instructions

必要なものは`cc`と`make`。

~~~sh
make                                            # ./codexionを作る
./codexion 4 410 200 100 100 5 0 edf            # シミュレーションを動かす
~~~

引数は全部必須である。

~~~sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
~~~

| 引数 | 単位 | 意味 |
| --- | --- | --- |
| `number_of_coders` | | コーダーとドングルの数 |
| `time_to_burnout` | ms | compileを始めてから次に始めるまでの上限 |
| `time_to_compile` | ms | compileの時間。この間ドングルを2個持つ |
| `time_to_debug` | ms | debugの時間 |
| `time_to_refactor` | ms | refactorの時間 |
| `number_of_compiles_required` | | 全員がこの回数compileしたら止まる |
| `dongle_cooldown` | ms | 返されたドングルが使えない時間 |
| `scheduler` | | `fifo`は列に並んだ順、`edf`は締め切り（`last_compile + time_to_burnout`）の早い順に渡す |

数は数字だけで書き、0から`INT_MAX`までにする（`number_of_coders`は1から）。
間違った入力では使い方を出し、終了コード1で終わる。

Makefileのルール

~~~sh
make          # ./codexionを作る（オブジェクトは.out/に置く）
make clean    # オブジェクトを消す
make fclean   # オブジェクトと./codexionを消す
make re       # 全部作り直す
~~~

## Example

~~~sh
./codexion 4 410 200 100 100 1 0 fifo
~~~

1行の形は`開始からのミリ秒 コーダー番号 内容`である。

~~~text
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling
0 3 has taken a dongle
0 3 has taken a dongle
0 3 is compiling
200 3 is debugging
200 1 is debugging
200 2 has taken a dongle
200 2 has taken a dongle
200 2 is compiling
200 4 has taken a dongle
200 4 has taken a dongle
200 4 is compiling
300 1 is refactoring
300 3 is refactoring
400 4 is debugging
400 2 is debugging
400 1 has taken a dongle
400 1 has taken a dongle
400 1 is compiling
400 3 has taken a dongle
400 3 has taken a dongle
400 3 is compiling
~~~

1と3はドングルを取り合わないので同時にcompileし、次に2と4がcompileする。
全員が410ミリ秒以内に次のcompileを始めている。
compileは終わった時点で数えるので、2と4が1回目を終えた400で止まる。

## Design: both dongles or none

コーダーは、1個を持ったままもう1個を待つことはない。2個を一度に取るか、1個も取らない。

**1. 申し込みとpriority**

ドングルはそれぞれ待ちの列（最小の二分ヒープ）を持つ。
1個のドングルを使うのは2人までなので、列に入る申し込みも2個までである。
待つ前に、コーダーは同じ申し込みを2個のドングルの列に入れる。

| scheduler | 申し込みのpriority（小さい方を先に渡す） |
| --- | --- |
| `fifo` | 列に並んだ時刻 |
| `edf` | `last_compile + time_to_burnout`。`last_compile`は前回compileを始めた時刻 |

**2. ドングルを取れる条件**

コーダー`c`がドングルを取れるのは、使用中でなく、列の一番上が`c`で、クールダウンが明けているときである。
2個とも取れれば、2個の列から申し込みを外し、2個を使用中にしてcompileする。
取れなければ、どちらかのドングルが変わるまで眠り、起きたら調べ直す。

~~~mermaid
flowchart TD
    A["firstと<br/>secondの<br/>mutexを<br/>順に持つ"] --> B["2個の列に<br/>申し込みを<br/>入れる"]
    B --> C{"止まった?"}
    C -- はい --> G["mutexを<br/>放して<br/>終わる"]
    C -- いいえ --> D{"2個とも取れる?"}
    D -- はい --> E["2個の列から<br/>申し込みを<br/>外し、2個を<br/>使用中にする"]
    E --> F["mutexを<br/>放して<br/>compileする"]
    D -- いいえ --> W["取れない方の<br/>ドングルで眠る"]
    W --> C
~~~

**3. 同点のとき**

priorityが同じになることがある。たとえば開始直後の`edf`では、全員の締め切りが`start + time_to_burnout`になる。
課題は`edf`の順を1つに決める同点の決まりを求めているので、次の順に並べる。

1. 番号が奇数（1、3、5…）の人を先にする
2. 奇数どうし、偶数どうしなら、番号の小さい人を先にする

番号の小さい順だけだと、開始直後に2が3を待たせる。3は1とドングルを取り合っていないのに待つことになる。
奇数を先にすれば、1と3が同時にcompileできる。
同点で勝った人はcompileの後に後ろのpriorityで申し込み直すので、次は負けた人が先に取る。

**4. 偶数の人の開始を遅らせる**

同点の決まりで比べるのは、同じ列に入った申し込みだけである。
スレッドが動き出す順はOSが決めるので、偶数の人が隣の奇数の人より先に列へ入って取ることがある。
`6 410 200 100 100 10 0`では、両方のschedulerで10回中6回これが起き、burn outした。

そこで偶数の人は、最初の申し込みの前に`time_to_compile / 2`待つ。
奇数の人が先に列へ入り、偶数の人はそのcompileが終わる前に列へ入る。
偶数の人は隣のcompileが終わるまでどのみち始められないので、締め切りは変わらない。

**5. コーダーが1人のとき**

ドングルが1個しかないので、compileできない。
そのコーダーはドングルを1個取ってログを1回出し、モニターがburn outを出すまで待つ。

### 課題で決まっていない所

課題文に書かれていない場合は、次のように決めた。

| 場合 | このプログラムの動き | 理由 |
| --- | --- | --- |
| `number_of_coders`が0 | 使い方を出し、終了コード1で終わる | コーダーがいなければシミュレーションにならない |
| `time_to_burnout`が0 | モニターが最初に調べた時点で`burned out`を出す | `now - last_compile >= 0`がすぐに成り立つ |
| `number_of_compiles_required`が0 | モニターが最初に調べた時点で止まる。その前にドングルを取ったログが少し出ることがある | 全員がすでに0回compileしている |
| `time_to_compile`、`time_to_debug`、`time_to_refactor`、`dongle_cooldown`が0 | 受け付ける。その段階は待たずに進む | 0ミリ秒待っても動きは壊れない |
| compileを数える時点 | compileが終わってドングルを返したときに1回数える。止まった後は数えない | 終わったcompileだけを数えるため |
| priorityが同じ | 奇数の人を先にし、奇数どうし・偶数どうしなら番号の小さい人を先にする | 課題が`edf`の順を1つに決めることを求めている。「3. 同点のとき」を参照 |
| 開始 | 偶数の人は最初の申し込みの前に`time_to_compile / 2`待つ | 偶数の人が隣の奇数の人より先に取らないようにするため。「4. 偶数の人の開始を遅らせる」を参照 |
| コーダーが1人 | 1個しかないドングルを取り、`time_to_burnout`でburn outする | compileにはドングルが2個要る。「5. コーダーが1人のとき」を参照 |

## Blocking cases handled

このプログラムで対処した並行処理の問題を、1つずつ「何が起きうるか」と「どう防いでいるか」の順に書く。

### デッドロックとCoffman条件

デッドロックは、次の4つの条件（Coffman条件）が全部そろったときに起きる。

1. 相互排除：1つの資源を同時に1人しか使えない
2. 保持して待つ：資源を持ったまま、別の資源を待つ
3. 横取りできない：人が持っている資源を取り上げられない
4. 循環して待つ：AがBを待ち、BがAを待つ、のように待ちが輪になる

1つでも崩せばデッドロックは起きない。このプログラムでは、ドングルとmutexでそれぞれ1つずつ崩している。

- ドングルでは「保持して待つ」を崩している。コーダーは2本のドングルを一度に取るか、1本も取らない。1本だけ持って待つことはない。ドングルを持つのはcompileの間だけで、compileは`time_to_compile`たてば必ず終わる。
- mutexでは「循環して待つ」を崩している。どのスレッドも、決まった同じ順番でmutexを取る（[mutexを持つ順](#mutexを持つ順)）。そのため、待ちが輪になることはない。

### 飢餓

飢餓とは、ある人がいつまでもドングルをもらえず、ほかの人ばかりが取り続けることである。

待っている人のうち、priorityが一番小さい人を`P`とする。`P`は、自分が欲しい2本のドングルのどちらの待ち行列でも先頭にいる。そのため`P`が待つのは、次の2つの場合だけである。

- ドングルを隣の人が使っているとき。compileが終われば返ってくる。
- ドングルがクールダウン中のとき。`dongle_cooldown`たてば使えるようになる。

後から並んだ人は、priorityが`P`より小さくない限り、`P`を追い越せない。`edf`では、締め切りが一番近い人が、締め切りの遠い人に追い越されることはない。

`fifo`は締め切りを見ずに、並んだ順に渡す。そのため、時間に余裕のない値ではburn outすることがある。課題がburn outしないことを求めているのは、間に合う値を与えたときの`edf`だけである。

### クールダウン

ドングルは、クールダウンが終わる時刻`available_at`を覚えている。
クールダウンが終わるのを待つだけの人は、`pthread_cond_timedwait`で`available_at`まで眠る。ほかの人から合図が来なくても、その時刻になれば自分で起きる。

### burn outの検出

`last_compile`は、compileを始めるたびにその時刻で書き換える。
モニターは約1ミリ秒ごとに全員を調べ、`now - last_compile >= time_to_burnout`になった人がいれば、すぐに`burned out`を出す。
`is_stopped`を立てることと`burned out`を出すことは、同じ`log_mtx`を持ったまま続けて行う。そのため、`burned out`の後にほかのログが出ることはない。
たとえばコーダーが1人で`time_to_burnout`が800なら、`burned out`は800か801に出る。

### ログの直列化

どのログも、`log_mtx`を持っている間に出す。出す前には、同じ`log_mtx`の中で`is_stopped`が立っていないかを調べる。
そのため、2つのログが1行の中で混ざることはなく、止まった後にログが出ることもない。

### 合図の取りこぼし（lost wake-up）

**起きうること**：コーダーが「ドングルはまだ取れない」と調べてから実際に眠るまでの間に、隣の人がドングルを返して合図を出すかもしれない。合図はそのとき眠っている人にしか届かない。そのため、これから眠る人は合図を受け取れず、ドングルが空いたのにずっと眠ったままになる。

**防ぎ方**：コーダーは、調べてから眠るまでずっと`d->mtx`を持っている。`pthread_cond_wait`は、眠るのと同時に`d->mtx`を放す。隣の人は、`d->mtx`を取らないとドングルを返せず、合図も出せない。そのため、合図が出るのは必ずコーダーが眠った後になり、取りこぼすことはない。

また、起こされても取れるとは限らない。理由もなく起きることがあり（spurious wakeup）、同時に起こされた別の人が先に取ることもある。そのため、起きたら必ずもう一度調べ直す。

### スレッドが動き出す時刻のずれ

**起きうること**：`pthread_create`で作ったスレッドがいつ動き出すかは、OSが決める。開始時刻`start`や`last_compile`を決める前にスレッドが動き出すと、決まっていない値を読んでしまう。

**防ぎ方**：`main`は`log_mtx`を持ったまま全スレッドを作り、`start`と全員の`last_compile`を書き込んでから`log_mtx`を放す。コーダーもモニターも、動き出すと最初に`log_mtx`を取ろうとする。そのため、開始時刻が決まるまで、誰も先に進めない。

また、偶数番号の人は、最初にドングルを申し込む前に`time_to_compile / 2`だけ待つ。そうすることで、偶数番号の人が隣の奇数番号の人より先にドングルを取ることはなくなる（Designの「4. 偶数の人の開始を遅らせる」）。

### 止まったときに待っているスレッドを起こす

**起きうること**：シミュレーションが止まったとき、ドングルを待って眠っているコーダーがいると、誰にも起こされずに眠り続ける。すると`pthread_join`がいつまでも終わらず、プログラムが終わらない。

**防ぎ方**：止めるとき、モニターは全ドングルの`cond`に`pthread_cond_broadcast`を出す。ドングルを待っていたコーダーは全員起きて、`is_stopped`を見て抜ける。
compile、debug、refactorの間は`sleep_ms`で待っている。`sleep_ms`は0.5ミリ秒ずつ眠り、そのたびに`is_stopped`を調べる。立っていればすぐに戻る。

### コーダーが1人のとき

**起きうること**：コーダーが1人だと、ドングルも1本しかない。左右のドングルが同じ1本になるので、2本を取るいつもの処理を使うと、同じmutexを2回取ろうとして、自分自身を待って止まってしまう。

**防ぎ方**：そのコーダーは、ドングルを取ったログを1回だけ出し、`sleep_ms`で`time_to_burnout`だけ待つ。mutexや条件変数では待たないので、モニターが`burned out`を出したら、すぐに抜けて終わる。

### 準備やスレッド作成に失敗したとき

**起きうること**：コーダーのスレッドを途中までしか作れなかったとき、そのまま始めると、作れた人だけでシミュレーションが進んでしまう。作れなかった人は一度もcompileしないので、実際には動いていない人の`burned out`が出ることになる。

**防ぎ方**：コーダーのスレッドを1本でも作れなければ、開始する前に`is_stopped`を立てる。作れたスレッドは動き出してすぐに止まるので、それらを`pthread_join`で待ってから、終了コード1で終わる。

メモリ、mutex、条件変数を用意できなかったときは、それまでに作ったものを壊して解放し、終了コード1で終わる。

## Thread synchronization mechanisms

### 使っている仕組み

使うのは`pthread_mutex_t`と`pthread_cond_t`だけで、独自のイベントの型は作っていない。
止まったことは、`is_stopped`と全ドングルの`cond`へのbroadcastで知らせる。

| 仕組み | 数 | 役目 |
| --- | --- | --- |
| `pthread_mutex_t mtx` | ドングルごとに1個 | そのドングルの`in_use`、`available_at`、待ちの列を守る |
| `pthread_cond_t cond` | ドングルごとに1個 | そのドングルを待つコーダーが、ここで眠る |
| `pthread_mutex_t progress_mtx` | 1個 | 全員の`last_compile`と`compile_count`を守る |
| `pthread_mutex_t log_mtx` | 1個 | 標準出力、`is_stopped`、`start`を守る |

### mutexを持つ順

全スレッドが次の順で持つ。

1. `first`（番号の小さい方のドングル）のmutex
2. `second`（もう1個のドングル）のmutex
3. `progress_mtx`か`log_mtx`。この2つを同時には持たない

逆の順で持つコードはない。
たとえばモニターはコーダーを起こすためにドングルのmutexを持つ前に`log_mtx`を放す。

### ドングル

取るときは、`first`、`second`の順にmutexを持ち、2個の列に申し込みを入れて、2個を調べる。
2個とも取れれば、申し込みを外して2個の`in_use`を立て、mutexを放す。

返すときは、`first`、`second`の順にmutexを持ち、`in_use`を下ろして`available_at`を決め、2個の`cond`にbroadcastしてからmutexを放す。

条件変数は1個のmutexと組で使うので、1回の待ちで見られるのはドングル1個だけである。
compileできないコーダーは次のように待つ。

1. 取れない方のドングルを`d`とする（2個とも取れなければ`first`）
2. もう1個のドングルのmutexを放し、反対隣の人が使えるようにする
3. `d->cond`で眠る。眠っている間は`d->mtx`が放される
4. 起きたら`d->mtx`を放し、`first`、`second`の順に持ち直して2個を調べ直す

4で持ち直すのは持つ順を守るためである。`d`が`second`のとき、`second`を持ったまま`first`を持つと順が逆になる。

### ログ

`log_print`は`log_mtx`を持ち、`is_stopped`が立っていなければ`時刻 コーダー番号 内容`を出して、mutexを放す。
`burned out`の行は、モニターが`is_stopped`を立てた直後に同じmutexの中で出す。

### モニターの状態とコーダーとのやり取り

コーダーとモニターは互いの関数を呼ばず、mutexで守った状態を共有する。

| 向き | データ | やり方 |
| --- | --- | --- |
| コーダーからモニター | `last_compile`、`compile_count` | コーダーが`progress_mtx`を持って書き、モニターが同じmutexを持って読む |
| モニターからコーダー | `is_stopped` | モニターが`log_mtx`を持って立て、全ドングルにbroadcastする。コーダーはループの中、`sleep_ms`の中、ドングルを待った後、ログを出す前に`log_mtx`を持って読む |

### 競合を防いでいる例

| 守るデータ | 守らないと起きること | 防ぎ方 |
| --- | --- | --- |
| ドングルの`in_use` | コーダーAとBが同時に`in_use == 0`を見て、2人とも同じドングルを取る | `in_use`はそのドングルの`mtx`を持っているときだけ読み書きする。先に`mtx`を持った1人だけが取れる |
| `last_compile` | コーダーが書き換えている途中にモニターが読み、burn outを見誤る | 書くコーダーも読むモニターも`progress_mtx`を持つ |
| 標準出力 | `burned out`の後に、ほかのコーダーのログが出る | `is_stopped`を立てるのも、ログを出すのも`log_mtx`の中で行う |
| `start` | `main`が`start`を決める前に、コーダーがそれを使ってログの時刻を計算する | `main`は`start`を決め終えるまで`log_mtx`を持ち、コーダーは最初に`log_mtx`を待つ |

## Testing

各入力をschedulerごとに10回動かした。表は`burned out`で終わった回数である。

| 入力 | `fifo` | `edf` |
| --- | ---: | ---: |
| `2 410 200 100 100 5 0` | 0 | 0 |
| `3 620 200 100 100 10 0` | 0 | 0 |
| `5 620 200 100 100 10 0` | 0 | 0 |
| `7 620 200 100 100 10 0` | 0 | 0 |
| `5 800 200 100 100 5 10`（クールダウン10） | 0 | 0 |
| `6 410 200 100 100 10 0` | 0 | 0 |
| `6 430 200 100 100 10 0` | 0 | 0 |
| `199 620 200 100 100 5 0` | 0 | 0 |
| `200 410 200 100 100 5 0` | 0 | 0 |
| `200 800 200 200 200 5 0` | 0 | 0 |
| `4 310 200 100 100 5 0`（間に合わない入力） | 10 | 10 |

ほかに確かめたこと

- `-fsanitize=thread`を付けて7入力（1、2、4、5、6、50人。クールダウンあり・なし）を動かし、警告は出なかった
- `leaks --atExit`で3入力を動かし、リークは0だった
- 間違った引数（0人、知らないscheduler、負の数、符号付き、`INT_MAX`を超える値）では、使い方を出して終了コード1で終わった

## Project structure

~~~text
.
├── Makefile
├── codexion.h   # 構造体とプロトタイプ
├── main.c       # 入り口
├── parse.c      # 引数の検査
├── init.c       # 確保と初期化
├── sim.c        # スレッドの開始、停止、join
├── coder.c      # compile、debug、refactorの繰り返し
├── dongle.c     # ドングル2個を取る・返す
├── heap.c       # 待ちの列（最小の二分ヒープ）
├── monitor.c    # burn outと完了の確認
├── log.c        # 直列化した出力
├── time.c       # now_msとsleep_ms
└── cleanup.c    # mutexの破棄とメモリの解放
~~~

## Resources

- POSIXスレッド
  [pthread_mutex_lock](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)、
  [pthread_cond_wait](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3p.html)、
  [pthread_cond_broadcast](https://man7.org/linux/man-pages/man3/pthread_cond_broadcast.3p.html)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/)
  のロック、条件変数、並行処理のバグの章
- [食事する哲学者の問題](https://ja.wikipedia.org/wiki/食事する哲学者の問題)
- [デッドロック](https://ja.wikipedia.org/wiki/デッドロック)
- [Earliest Deadline First](https://ja.wikipedia.org/wiki/Earliest_Deadline_First)
- [二分ヒープ](https://ja.wikipedia.org/wiki/二分ヒープ)

### AI usage

AIは次の部分で利用した。

| 部分 | 利用のしかた |
| --- | --- |
| 課題文の読解 | 同点の決まりや`edf`での飢餓の防止など、要件の確認 |
| 設計の補助 | デッドロックを起こさずにドングルを2個取る方法、同点の決まり、開始の遅らせ方、ドングルごとのmutexの検討 |
| コードのレビュー | 作者が書いたコードのレビューと、誤りやNormの違反の指摘 |
| テスト | 繰り返し実行、`-fsanitize=thread`、`leaks`のためのシェルのループの作成 |
| `README.md` | 校正と英語訳の生成 |

生成した内容はすべて、課題文、`norminette`、`-fsanitize=thread`、`leaks`、上の入力の繰り返し実行で確かめた。
提出したコードを理解し、説明し、保守する責任は作者にある。

</details>
