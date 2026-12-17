*This project has been created as part of the 42 curriculum by tsito.*

<h1 align="center">Codexion</h1>

<p align="center">
  <strong>Fair dongle sharing for a table of compiling coders</strong>
  <br>
  Every coder is a thread, every dongle is guarded by its own mutex, and nobody burns out when the parameters allow it.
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

Codexion is a 42 curriculum project about threads and shared resources.
`N` coders sit around a circular table with `N` USB dongles, one between each
pair of neighbors. Each coder repeats the same cycle: compile, debug, refactor.
Compiling requires both adjacent dongles at the same time, and a coder burns
out if they have not started compiling within `time_to_burnout` milliseconds
of their previous compile (or of the start of the simulation).

Each coder runs in its own thread. When two coders want the same dongle, the
dongle is granted according to the chosen scheduler: `fifo` serves coders in
the order they join the queue, and `edf` serves the coder with the earliest
burnout deadline. A released dongle stays unavailable for `dongle_cooldown`
milliseconds. A separate monitor thread detects burnout and stops the
simulation, or stops it once every coder has compiled enough times.

The program uses only the functions allowed by the subject, no global
variables, and a hand-written binary heap as the priority queue. The code
passes `norminette`, and runs without warnings under `-fsanitize=thread` and
without leaks under `leaks --atExit`.

## Instructions

Requirements: a C compiler available as `cc` and `make`.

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

Each line is `timestamp_in_ms coder_number message`. The timestamp counts
from the start of the simulation, and coders are numbered from 1.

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

Coders 1 and 3 do not share a dongle, so they compile together, then 2 and 4
do. Every coder starts compiling within 410 ms of the previous start. A
compile is counted when it finishes, so the simulation stops at 400, when 2
and 4 complete their first compile.

## Design: both dongles or none

A coder never holds one dongle while waiting for the other. They take both
dongles in one step, or none.

**1. Requests and priorities**

Each dongle has a waiting queue: a binary min-heap of requests. A dongle is
shared by at most two coders, so the heap holds at most two requests. Before
waiting, a coder pushes the same request into the queues of both of their
dongles.

| Scheduler | Priority of a request (smaller is served first) |
| --- | --- |
| `fifo` | Time the coder joined the queue |
| `edf` | `last_compile + time_to_burnout`, where `last_compile` is the start of the previous compile |

**2. When a dongle is ready**

A dongle is ready for coder `c` when all three conditions hold:

- it is not in use,
- `c` is at the top of its queue,
- its cooldown has passed.

When both dongles are ready, the coder removes their request from both
queues, marks both dongles as in use, and starts compiling. Otherwise they
sleep until one of the dongles changes, then check again.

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

Two requests can have the same priority, for example at the start, when every
deadline under `edf` is `start + time_to_burnout`. The subject asks for a
tie-break rule that makes `edf` fully deterministic. When two requests in the
same queue have the same priority:

1. the coder with an odd number (1, 3, 5, ...) is served first,
2. between two odd or two even numbers, the smaller number is served first.

Serving only the smaller number first would let coder 2 block coder 3 at the
start, even though 3 does not compete with 1. With odd numbers first, 1 and 3
are both at the top of their queues and compile together. A coder that wins a
tie requests again after compiling with a later priority, so the coder who
lost the tie is served next.

**4. Delayed start for even numbers**

The tie-break rule only compares requests that are already in the same queue.
Threads start in an order chosen by the OS, so an even-numbered coder could
reach a queue before their odd-numbered neighbor and take the dongles first.
With `6 410 200 100 100 10 0`, this happened in 6 of 10 runs under both
schedulers and caused a burnout.

Coders with an even number therefore wait `time_to_compile / 2` before their
first request. Odd-numbered coders reach the queues first and start
compiling, and the even-numbered coders join the queues before those compiles
end. The deadline does not move: even-numbered coders could not start before
their neighbors finish compiling anyway. With 200 coders, the first 100
compiles all start with odd-numbered coders.

**5. One coder**

With one coder there is only one dongle, so compiling is impossible. The coder
takes the single dongle, logs it once, and waits until the monitor reports the
burnout.

### Decisions not fixed by the subject

| Case | Behavior |
| --- | --- |
| `number_of_coders` is 0 | Rejected as invalid input |
| Other arguments are 0 | Accepted. `number_of_compiles_required` 0 stops the simulation at the monitor's first check |
| When a compile is counted | When it finishes and the dongles are returned, if the simulation has not stopped |
| Equal priorities | Odd-numbered coder first, then the smaller number (see above) |
| Start of the simulation | Even-numbered coders wait `time_to_compile / 2` (see above) |
| One coder | Takes one dongle and burns out at `time_to_burnout` |

## Blocking cases handled

**Deadlock and Coffman's conditions**

A deadlock needs all four Coffman conditions: mutual exclusion, hold and wait,
no preemption, and circular wait. Breaking one is enough.

- Dongles: a coder holds no dongle while waiting, so *hold and wait* never
  happens. Dongles are held only while compiling, and compiling always ends
  after `time_to_compile`.
- Mutexes: every thread locks in the same global order (see
  [Lock order](#lock-order)), so *circular wait* never happens.

**Starvation**

Take the waiting coder `P` whose request has the smallest priority. No request
in `P`'s two queues comes before `P`, so `P` is at the top of both. `P` can
only be waiting for a dongle in use (it is returned after `time_to_compile`)
or for a cooldown (it ends after `dongle_cooldown`). A coder who arrives later
cannot overtake `P` unless their priority is smaller. Under `edf`, the coder
with the earliest deadline is therefore never overtaken by a coder with a
later one.

This is an ordering guarantee, not a guarantee that every input succeeds.
With `4 310 200 100 100 5 0`, only two coders can compile at once: the first
pair compiles from 0 to 200 and the second pair from 200 to 400, so the first
pair cannot start again before its 310 ms deadline.
Under `fifo`, dongles are granted without looking at deadlines: across 80 runs
of `6 410 200 100 100 10 0 fifo`, which leaves only 10 ms of margin, one run
burned out. The subject requires liveness only under `edf`.

**Cooldown handling**

Each dongle stores `available_at`, the time when its cooldown ends. A coder
waiting only for the cooldown uses `pthread_cond_timedwait` with
`available_at` as the deadline, so they wake up on time even if nobody signals.

**Precise burnout detection**

`last_compile` is written at the start of each compile. The monitor thread
checks every coder about once per millisecond and reports a burnout as soon as
`now - last_compile >= time_to_burnout`. Setting the stop flag and printing
`burned out` happen under the same lock, so no other message can appear after
it. With one coder and `time_to_burnout` 800, the message is printed at 800 or
801.

**Log serialization**

Every message is printed while holding `log_mtx`, so two messages never share
a line. The stop flag is read under the same lock before printing, so nothing
is printed after the simulation stops.

**Stopping sleeping threads**

When the simulation stops, the monitor broadcasts on the condition variable of
every dongle, so coders waiting in the queues wake up and leave.
Compiling, debugging and refactoring are done by `sleep_ms`, which sleeps in
steps of 0.5 ms and returns as soon as the simulation stops.

**Failures**

If memory, a mutex or a condition variable cannot be set up, everything
created so far is destroyed and freed, and the program exits with status 1. If a coder thread cannot be created, the
simulation is stopped, the threads already created are joined, and the
program exits with status 1.

## Thread synchronization mechanisms

| Primitive | Owner | Protects or coordinates |
| --- | --- | --- |
| `pthread_mutex_t mtx` | each dongle | `in_use`, `available_at`, and the waiting queue of that dongle |
| `pthread_cond_t cond` | each dongle | Waiting for that dongle to change: broadcast when it is returned and when the simulation stops |
| `pthread_mutex_t progress_mtx` | simulation | `last_compile` and `compile_count` of every coder |
| `pthread_mutex_t log_mtx` | simulation | Standard output, the stop flag `is_stopped`, and the start gate |

### Lock order

Every thread follows the same order:

1. the mutex of `first`, the dongle with the smaller index,
2. the mutex of `second`, the other dongle,
3. `progress_mtx` or `log_mtx`, never both at once.

No code locks in the reverse order. In particular, the monitor releases
`log_mtx` before it locks the dongle mutexes to wake the coders.

### Waiting on two dongles with one condition variable

A condition variable is paired with a single mutex, so one wait can only watch
one dongle. A coder who cannot compile:

1. chooses the dongle `d` that is not ready (`first` if neither is ready),
2. unlocks the other dongle, so that its other neighbor can still use it,
3. waits on `d->cond`, which releases `d->mtx` while sleeping,
4. on waking, unlocks `d->mtx`, then locks `first` and `second` again in order
   and checks both dongles again.

Step 4 keeps the lock order: if `d` is `second`, locking `first` while still
holding `second` would reverse it.

### Examples of race conditions prevented

| Shared data | Race without protection | Prevention |
| --- | --- | --- |
| Two coders take the same dongle | Both see `in_use == 0` and both take it | `in_use` is read and written only while holding that dongle's `mtx` |
| `last_compile` | The monitor reads it while a coder writes it | Both sides use `progress_mtx` |
| A lost wake-up | A coder checks a dongle, its owner returns it and signals, then the coder sleeps forever | The check and `pthread_cond_wait` happen while holding `d->mtx`, and the owner needs that same mutex to return the dongle and signal, so the signal always arrives after the coder is asleep |
| A message after `burned out` | A coder prints right after the burnout message | The stop flag and every print use `log_mtx` |
| Reading `start` too early | A coder logs before the start time is set | `main` holds `log_mtx` while creating the threads and setting `start`; every coder reads the stop flag under `log_mtx` first, so they wait until `start` is set |

### Communication between coders and the monitor

Coders and the monitor never talk directly. They share state under mutexes:

- coders write `last_compile` and `compile_count` under `progress_mtx`, and the
  monitor reads them under the same mutex,
- the monitor sets `is_stopped` under `log_mtx` and broadcasts on every
  dongle, and coders read `is_stopped` in their loops and in `sleep_ms`.

## Testing

Each input was run 10 times with each scheduler. The table shows how many runs
ended with `burned out`.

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

AI was used in the following areas of the project:

| Part | How AI was used |
| --- | --- |
| Reading the subject | Clarifying the requirements, such as the tie-break rule and liveness under `edf` |
| Design support | Discussing how to take two dongles without deadlock, the tie-break rule, the delayed start, and one mutex per dongle |
| Code review | Reviewing the code written by the author and pointing out bugs and Norm errors |
| Testing | Writing shell loops for repeated runs, `-fsanitize=thread` and `leaks` |
| `README.md` | Proofreading and generating the English translation |

All generated content was checked against the subject with `norminette`,
`-fsanitize=thread`, `leaks`, and repeated runs of the inputs above. These
uses are disclosed to keep the review process transparent. The author remains
responsible for understanding, explaining, and maintaining all submitted code.

---

## Japanese

<details>
<summary><strong>open</strong></summary>

## Description

Codexionはスレッドと共有資源を扱う42cursusの課題である。`N`人のコーダーが
円いテーブルに座り、隣り合う2人の間にUSBドングルが1個ずつ、全部で`N`個置かれて
いる。コーダーはcompile、debug、refactorを繰り返す。compileには両隣のドングル
2個が同時に要る。前回のcompileを始めてから（または開始から）`time_to_burnout`
ミリ秒以内に次のcompileを始められないと、そのコーダーはburn outする。

コーダーは1人1スレッドで動く。2人が同じドングルを求めたときは、指定した
schedulerで渡す相手を決める。`fifo`は列に並んだ順、`edf`はburn outの締め切りが
早い順に渡す。返されたドングルは`dongle_cooldown`ミリ秒のあいだ使えない。
モニター用の別スレッドがburn outを見つけてシミュレーションを止める。全員が
決められた回数compileしたときも止める。

課題で許された関数だけを使い、グローバル変数は使わない。優先度付きの列には
自作の二分ヒープを使う。コードは`norminette`を通り、`-fsanitize=thread`での
警告と`leaks --atExit`でのリークはない。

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

1行の形は`開始からのミリ秒 コーダー番号 内容`である。コーダー番号は1から数える。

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

1と3はドングルを取り合わないので同時にcompileし、次に2と4が同時にcompileする。
全員が前回compileを始めてから410ミリ秒以内に次を始めている。compileは終わった
時点で数えるので、2と4が1回目を終えた400で止まる。

## Design: both dongles or none

コーダーは、1個を持ったままもう1個を待つことはない。2個を一度に取るか、1個も
取らないかのどちらかである。

**1. 申し込みとpriority**

ドングルはそれぞれ待ちの列を持つ。列は申し込みを入れる最小の二分ヒープである。
1個のドングルを使うのは多くても2人なので、ヒープには申し込みが2個までしか
入らない。待つ前に、コーダーは同じ申し込みを2個のドングルの列の両方に入れる。

| scheduler | 申し込みのpriority（小さい方を先に渡す） |
| --- | --- |
| `fifo` | 列に並んだ時刻 |
| `edf` | `last_compile + time_to_burnout`。`last_compile`は前回compileを始めた時刻 |

**2. ドングルを取れる条件**

コーダー`c`がドングルを取れるのは、次の3つが全部そろったときである。

- 使用中でない
- 列の一番上が`c`である
- クールダウンが明けている

2個とも取れるなら、2個の列から自分の申し込みを外し、2個を使用中にしてcompile
を始める。取れなければ、どちらかのドングルが変わるまで眠り、起きたら調べ直す。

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

申し込みのpriorityが同じになることがある。たとえば開始直後の`edf`では、全員の
締め切りが`start + time_to_burnout`になる。課題は`edf`の順番を1つに決める
ための同点の決まりを求めている。同じ列でpriorityが同じ2人は、次の順に並べる。

1. 番号が奇数（1、3、5…）の人を先にする
2. 奇数どうし、偶数どうしなら、番号の小さい人を先にする

番号の小さい人を先にするだけだと、開始直後に2が3の邪魔をする。3は1とドングルを
取り合っていないのに待たされる。奇数の人を先にすると、1と3がどちらも列の一番上
になり、同時にcompileできる。同点で勝った人はcompileした後に後ろのpriorityで
申し込み直すので、次は負けた人が先に取る。

**4. 偶数の人の開始を遅らせる**

同点の決まりで比べるのは、同じ列に入っている申し込みどうしである。スレッドが
動き出す順はOSが決めるので、偶数の人が隣の奇数の人より先に列へ入り、先に取る
ことがある。`6 410 200 100 100 10 0`では、両方のschedulerで10回中6回これが
起き、burn outした。

そこで、番号が偶数の人は、最初の申し込みの前に`time_to_compile / 2`だけ待つ。
奇数の人が先に列へ入ってcompileを始め、偶数の人はそのcompileが終わる前に列へ
入る。締め切りは変わらない。偶数の人は、遅らせなくても隣の人のcompileが終わる
までは始められない。200人のとき、最初の100回のcompileは全部奇数の人が始めた。

**5. コーダーが1人のとき**

1人だとドングルは1個しかないので、compileできない。そのコーダーはドングルを
1個取ってログを1回出し、モニターがburn outを出すまで待つ。

### 課題で決まっていない所

| 場合 | 動き |
| --- | --- |
| `number_of_coders`が0 | 間違った入力として受け付けない |
| ほかの引数が0 | 受け付ける。`number_of_compiles_required`が0なら、モニターが最初に調べた時点で止まる |
| compileを数える時点 | compileが終わってドングルを返した後。止まっていなければ数える |
| priorityが同じ | 奇数の人を先、次に番号の小さい人を先（上の3） |
| 開始 | 偶数の人は`time_to_compile / 2`待つ（上の4） |
| コーダーが1人 | ドングルを1個取り、`time_to_burnout`でburn outする |

## Blocking cases handled

**デッドロックとCoffman条件**

デッドロックが起きるには、Coffman条件の4つ（相互排除、保持して待つ、横取り
できない、循環して待つ）が全部そろう必要がある。1つでも崩せば起きない。

- ドングルでは、待っている間は1個も持たないので、「保持して待つ」が起きない。
  ドングルを持つのはcompile中だけで、compileは`time_to_compile`で必ず終わる。
- mutexでは、全スレッドが同じ順で持つ（[Lock order](#lock-order-1)）ので、「循環して
  待つ」が起きない。

**飢餓**

待っている人のうち、priorityが一番小さい人を`P`とする。`P`の2個の列には`P`より
先の人がいないので、`P`は両方の列の一番上にいる。`P`が待つのは、ドングルが
使用中のとき（`time_to_compile`で返る）と、クールダウンのとき
（`dongle_cooldown`で明ける）だけである。後から来た人は、priorityが`P`より
小さくない限り`P`を追い越せない。`edf`では、締め切りが一番早い人が、締め切りの
遅い人に追い越されることはない。

これは順番の保証で、どの入力でも間に合うという保証ではない。
`4 310 200 100 100 5 0`では同時にcompileできるのが2人だけである。1組目が
0〜200、2組目が200〜400にcompileするので、1組目は締め切りの310までに次を
始められない。`fifo`は締め切りを見ずに渡す。余裕が10ミリ秒しかない
`6 410 200 100 100 10 0 fifo`を80回動かすと、1回burn outした。課題がburn out
しないことを求めているのは`edf`だけである。

**クールダウン**

ドングルはクールダウンが明ける時刻`available_at`を持つ。クールダウンだけを
待っている人は、`available_at`を期限にして`pthread_cond_timedwait`で眠る。誰も
合図を出さなくても、時刻が来れば起きる。

**burn outの検出**

`last_compile`はcompileを始めるたびに書く。モニターは約1ミリ秒ごとに全員を調べ、
`now - last_compile >= time_to_burnout`になったらすぐにburn outを出す。
`is_stopped`を立てるのと`burned out`を出すのは同じmutexの中で行うので、その後に
ほかのログは出ない。1人で`time_to_burnout`が800のとき、800か801に出る。

**ログの直列化**

どのログも`log_mtx`を持って出すので、2つのログが1行に混ざらない。出す前に同じ
mutexの中で`is_stopped`を調べるので、止まった後は何も出ない。

**眠っているスレッドを止める**

止まるとき、モニターは全ドングルの条件変数にbroadcastする。列で待っている
コーダーは起きて抜ける。compile、debug、refactorの間は`sleep_ms`で待つ。
`sleep_ms`は0.5ミリ秒ずつ眠り、止まったらすぐに戻る。

**失敗したとき**

メモリ、mutex、条件変数を用意できなかったときは、それまでに作ったものを壊して
解放し、終了コード1で終わる。
コーダーのスレッドを作れなかったときは、シミュレーションを止め、作れたスレッドを
joinして、終了コード1で終わる。

## Thread synchronization mechanisms

| 仕組み | 持ち主 | 守るもの・調整すること |
| --- | --- | --- |
| `pthread_mutex_t mtx` | ドングルごと | そのドングルの`in_use`、`available_at`、待ちの列 |
| `pthread_cond_t cond` | ドングルごと | そのドングルの変化を待つ。返したときと止まったときにbroadcastする |
| `pthread_mutex_t progress_mtx` | シミュレーション | 全員の`last_compile`と`compile_count` |
| `pthread_mutex_t log_mtx` | シミュレーション | 標準出力、止まったかどうかを表す`is_stopped`、開始の合図 |

### Lock order

全スレッドが次の順で持つ。

1. `first`（番号の小さい方のドングル）のmutex
2. `second`（もう1個のドングル）のmutex
3. `progress_mtx`か`log_mtx`。この2つを同時には持たない

逆の順で持つコードはない。たとえばモニターはコーダーを起こすためにドングルの
mutexを持つ前に、`log_mtx`を放す。

### 1個の条件変数で2個のドングルを待つ

条件変数は1個のmutexと組にして使うので、1回の待ちで見られるのはドングル1個
だけである。compileできないコーダーは次のように待つ。

1. 取れない方のドングルを`d`とする（2個とも取れなければ`first`）
2. もう1個のドングルのmutexを放す。そのドングルを使う反対隣の人が使えるように
   するためである
3. `d->cond`で眠る。眠っている間は`d->mtx`が放される
4. 起きたら`d->mtx`を放し、`first`、`second`の順に持ち直して、2個を調べ直す

4で持ち直すのは、持つ順を守るためである。`d`が`second`のとき、`second`を
持ったまま`first`を持つと順が逆になる。

### 競合を防いでいる例

| 共有するもの | 守らないと起きること | 防ぎ方 |
| --- | --- | --- |
| 2人が同じドングルを取る | 2人とも`in_use == 0`を見て、2人とも取る | `in_use`はそのドングルの`mtx`を持って読み書きする |
| `last_compile` | コーダーが書いている途中にモニターが読む | 両方が`progress_mtx`を使う |
| 起こす合図の取りこぼし | 調べた直後に持ち主が返して合図を出し、その後に眠って起きなくなる | 調べるのと`pthread_cond_wait`を`d->mtx`を持ったまま行う。持ち主が返して合図を出すにも同じmutexが要るので、合図は必ず眠った後に届く |
| `burned out`の後のログ | burn outのすぐ後にコーダーがログを出す | `is_stopped`とすべての出力が`log_mtx`を使う |
| `start`を早く読む | 開始時刻が決まる前にコーダーがログを出す | `main`はスレッドを作って`start`を決める間`log_mtx`を持つ。コーダーは最初に`log_mtx`を持って`is_stopped`を読むので、`start`が決まるまで待つ |

### コーダーとモニターのやり取り

コーダーとモニターは直接やり取りせず、mutexで守った状態を共有する。

- コーダーは`progress_mtx`を持って`last_compile`と`compile_count`を書き、
  モニターは同じmutexを持って読む
- モニターは`log_mtx`を持って`is_stopped`を立て、全ドングルにbroadcastする。
  コーダーはループの中と`sleep_ms`の中で`is_stopped`を読む

## Testing

各入力を、schedulerごとに10回ずつ動かした。表は`burned out`で終わった回数で
ある。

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

- `-fsanitize=thread`を付けて7入力（1、2、4、5、6、50人。クールダウンあり・
  なし）を動かし、警告は出なかった
- `leaks --atExit`で3入力を動かし、リークは0だった
- 間違った引数（0人、知らないscheduler、負の数、符号付き、`INT_MAX`を超える値）
  では、使い方を出して終了コード1で終わった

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
- [Earliest deadline first scheduling](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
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

生成した内容はすべて、課題文、`norminette`、`-fsanitize=thread`、`leaks`、上の
入力の繰り返し実行に照らして確認している。レビューの透明性を保つために利用箇所を
明示しているが、提出したコードを理解し、説明し、保守する責任は作者にある。

</details>
