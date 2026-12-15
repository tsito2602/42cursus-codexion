/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 18:30:07 by tsito             #+#    #+#             */
/*   Updated: 2026/12/14 19:18:55 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	make_request(t_coder *c, t_dongle *d, t_request *req)
{
	int	next;

	req->coder_id = c->id;
	next = d->next_ticket;
	if (c->sim->args.is_edf)
	{
		pthread_mutex_lock(&c->sim->progress_mtx);
		req->priority = c->last_compile + c->sim->args.burnout_ms;
		pthread_mutex_unlock(&c->sim->progress_mtx);
	}
	else
		req->priority = next;
	req->ticket = next;
	d->next_ticket++;
}

static void	wait_until(long ms, t_dongle *d)
{
	struct timespec	ts;

	ts.tv_sec = ms / 1000;
	ts.tv_nsec = (ms % 1000) * 1000000;
	pthread_cond_timedwait(&d->cond, &d->mtx, &ts);
}

static int	can_take(t_dongle *d, t_request *req)
{
	if (d->in_use)
		return (0);
	if (d->waiters.requests[0].ticket != req->ticket)
		return (0);
	if (now_ms() < d->available_at)
		return (0);
	return (1);
}

int	dongle_take(t_coder *c, t_dongle *d)
{
	t_request	req;

	pthread_mutex_lock(&d->mtx);
	make_request(c, d, &req);
	heap_push(&d->waiters, req);
	while (!sim_is_stopped(c->sim) && !can_take(d, &req))
	{
		if (d->in_use || d->waiters.requests[0].ticket != req.ticket)
			pthread_cond_wait(&d->cond, &d->mtx);
		else
			wait_until(d->available_at, d);
	}
	if (sim_is_stopped(c->sim))
	{
		pthread_mutex_unlock(&d->mtx);
		return (1);
	}
	heap_pop(&d->waiters);
	d->in_use = 1;
	pthread_mutex_unlock(&d->mtx);
	return (0);
}

void	dongle_release(t_coder *c, t_dongle *d)
{
	pthread_mutex_lock(&d->mtx);
	d->in_use = 0;
	d->available_at = now_ms() + c->sim->args.cooldown_ms;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mtx);
}
