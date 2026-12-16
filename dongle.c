/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 18:30:07 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 18:36:02 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static long	reserve(t_coder *c)
{
	t_request	req;
	long		priority;

	req.coder_id = c->id;
	if (c->sim->args.is_edf)
	{
		pthread_mutex_lock(&c->sim->progress_mtx);
		priority = c->last_compile + c->sim->args.burnout_ms;
		pthread_mutex_unlock(&c->sim->progress_mtx);
	}
	else
		priority = now_ms();
	req.priority = priority;
	heap_push(&c->left->waiters, req);
	heap_push(&c->right->waiters, req);
	return (priority);
}

static int	is_ready(t_dongle *d, int id, long priority)
{
	t_request	top;

	top = d->waiters.requests[0];
	if (d->in_use)
		return (0);
	if (top.coder_id != id && top.priority < priority)
		return (0);
	if (now_ms() < d->available_at)
		return (0);
	return (1);
}

static void	wait_dongles(t_coder *c)
{
	long			available_at;
	struct timespec	ts;

	if (c->left->available_at < c->right->available_at)
		available_at = c->right->available_at;
	else
		available_at = c->left->available_at;
	if (now_ms() < available_at)
	{
		ts.tv_sec = available_at / 1000;
		ts.tv_nsec = (available_at % 1000) * 1000000;
		pthread_cond_timedwait(&c->sim->dongles_cond, &c->sim->dongles_mtx,
			&ts);
	}
	else
		pthread_cond_wait(&c->sim->dongles_cond, &c->sim->dongles_mtx);
}

int	dongles_take(t_coder *c)
{
	long			priority;
	pthread_mutex_t	*mtx;

	mtx = &c->sim->dongles_mtx;
	pthread_mutex_lock(mtx);
	priority = reserve(c);
	while (!sim_is_stopped(c->sim))
	{
		if (is_ready(c->left, c->id, priority) && is_ready(c->right, c->id,
				priority))
			break ;
		wait_dongles(c);
	}
	if (sim_is_stopped(c->sim))
	{
		pthread_mutex_unlock(mtx);
		return (1);
	}
	heap_remove(&c->left->waiters, c->id);
	heap_remove(&c->right->waiters, c->id);
	c->left->in_use = 1;
	c->right->in_use = 1;
	pthread_mutex_unlock(mtx);
	return (0);
}

void	dongles_release(t_coder *c)
{
	pthread_mutex_t	*mtx;
	long			available_at;

	mtx = &c->sim->dongles_mtx;
	available_at = now_ms() + c->sim->args.cooldown_ms;
	pthread_mutex_lock(mtx);
	c->left->in_use = 0;
	c->right->in_use = 0;
	c->left->available_at = available_at;
	c->right->available_at = available_at;
	pthread_cond_broadcast(&c->sim->dongles_cond);
	pthread_mutex_unlock(mtx);
}
