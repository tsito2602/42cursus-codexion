/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/13 20:04:48 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 22:17:04 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>

# define ARG_COUNT 8
# define NUM_ARG_COUNT 7
# define HEAP_MAX 2

typedef struct s_args
{
	int					coders_count;
	long				burnout_ms;
	long				compile_ms;
	long				debug_ms;
	long				refactor_ms;
	int					compiles_required;
	long				cooldown_ms;
	int					is_edf;
}						t_args;

typedef struct s_request
{
	int					coder_id;
	long				priority;
	int					ticket;
}						t_request;

typedef struct s_heap
{
	t_request			requests[HEAP_MAX];
	int					count;
}						t_heap;

typedef struct s_dongle
{
	pthread_mutex_t		mtx;
	pthread_cond_t		cond;
	t_heap				waiters;
	int					in_use;
	long				available_at;
	int					next_ticket;
}						t_dongle;

typedef struct s_sim	t_sim;

typedef struct s_coder
{
	int					id;
	t_dongle			*first;
	t_dongle			*second;
	long				last_compile;
	int					compile_count;
	pthread_t			thread;
	t_sim				*sim;
}						t_coder;

struct					s_sim
{
	t_args				args;
	long				start;
	int					is_stopped;
	pthread_mutex_t		progress_mtx;
	pthread_mutex_t		log_mtx;
	t_coder				*coders;
	t_dongle			*dongles;
	pthread_t			monitor;
};

int						parse_args(int ac, char **av, t_args *args);
long					now_ms(void);
void					sleep_ms(t_sim *sim, long ms);
void					destroy_dongles(t_sim *sim, int n);
void					free_dongles_and_coders(t_sim *sim);
void					log_print(t_coder *c, const char *msg);
void					destroy_sim(t_sim *sim);
int						init_sim(t_sim *sim, t_args *args);
void					heap_push(t_heap *h, t_request req);
t_request				heap_pop(t_heap *h);
int						sim_is_stopped(t_sim *sim);
int						sim_run(t_sim *sim);
void					sim_stop(t_sim *sim, t_coder *burned);
int						dongle_take(t_coder *c, t_dongle *d);
void					dongle_release(t_coder *c, t_dongle *d);
void					*coder_routine(void *arg);
void					*monitor_routine(void *arg);

#endif
