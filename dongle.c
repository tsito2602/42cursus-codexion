/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 18:30:07 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 23:40:41 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	reserve(t_coder *c)
{
	t_request	req;

	req.coder_id = c->id;
	if (c->sim->args.is_edf)
	{
		pthread_mutex_lock(&c->sim->progress_mtx);
		req.priority = c->last_compile + c->sim->args.burnout_ms;
		pthread_mutex_unlock(&c->sim->progress_mtx);
	}
	else
		req.priority = now_ms();
	heap_push(&c->first->waiters, req);
	heap_push(&c->second->waiters, req);
}

static int	is_ready(t_dongle *d, int id)
{
	t_request	top;

	top = d->waiters.requests[0];
	if (d->in_use)
		return (0);
	if (top.coder_id != id)
		return (0);
	if (now_ms() < d->available_at)
		return (0);
	return (1);
}

static void	wait_dongles(t_coder *c)
{
	t_dongle		*d;
	t_dongle		*other;
	struct timespec	ts;

	d = c->first;
	other = c->second;
	if (is_ready(c->first, c->id))
	{
		d = c->second;
		other = c->first;
	}
	pthread_mutex_unlock(&other->mtx);
	if (now_ms() < d->available_at)
	{
		ts.tv_sec = d->available_at / 1000;
		ts.tv_nsec = (d->available_at % 1000) * 1000000;
		pthread_cond_timedwait(&d->cond, &d->mtx, &ts);
	}
	else
		pthread_cond_wait(&d->cond, &d->mtx);
	pthread_mutex_unlock(&d->mtx);
	pthread_mutex_lock(&c->first->mtx);
	pthread_mutex_lock(&c->second->mtx);
}

int	dongles_take(t_coder *c)
{
	int	is_stopped;

	pthread_mutex_lock(&c->first->mtx);
	pthread_mutex_lock(&c->second->mtx);
	reserve(c);
	while (!sim_is_stopped(c->sim))
	{
		if (is_ready(c->first, c->id) && is_ready(c->second, c->id))
			break ;
		wait_dongles(c);
	}
	is_stopped = sim_is_stopped(c->sim);
	if (!is_stopped)
	{
		heap_remove(&c->first->waiters, c->id);
		heap_remove(&c->second->waiters, c->id);
		c->first->in_use = 1;
		c->second->in_use = 1;
	}
	pthread_mutex_unlock(&c->second->mtx);
	pthread_mutex_unlock(&c->first->mtx);
	return (is_stopped);
}

void	dongles_release(t_coder *c)
{
	long	available_at;

	available_at = now_ms() + c->sim->args.cooldown_ms;
	pthread_mutex_lock(&c->first->mtx);
	pthread_mutex_lock(&c->second->mtx);
	c->first->in_use = 0;
	c->second->in_use = 0;
	c->first->available_at = available_at;
	c->second->available_at = available_at;
	pthread_cond_broadcast(&c->first->cond);
	pthread_cond_broadcast(&c->second->cond);
	pthread_mutex_unlock(&c->second->mtx);
	pthread_mutex_unlock(&c->first->mtx);
}
