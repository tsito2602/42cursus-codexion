/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 19:12:09 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 23:42:37 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

static int	create_coders_threads(t_sim *sim)
{
	int		i;
	t_coder	*c;

	i = 0;
	while (i < sim->args.coders_count)
	{
		c = &sim->coders[i];
		if (pthread_create(&c->thread, NULL, coder_routine, c) != 0)
			break ;
		i++;
	}
	return (i);
}

int	sim_is_stopped(t_sim *sim)
{
	int	is_stopped;

	pthread_mutex_lock(&sim->log_mtx);
	is_stopped = sim->is_stopped;
	pthread_mutex_unlock(&sim->log_mtx);
	return (is_stopped);
}

void	sim_stop(t_sim *sim, t_coder *burned)
{
	int			i;
	t_dongle	*d;

	pthread_mutex_lock(&sim->log_mtx);
	sim->is_stopped = 1;
	if (burned != NULL)
		printf("%ld %d %s\n", now_ms() - sim->start, burned->id + 1,
			"burned out");
	pthread_mutex_unlock(&sim->log_mtx);
	i = 0;
	while (i < sim->args.coders_count)
	{
		d = &sim->dongles[i++];
		pthread_mutex_lock(&d->mtx);
		pthread_cond_broadcast(&d->cond);
		pthread_mutex_unlock(&d->mtx);
	}
}

int	sim_run(t_sim *sim)
{
	int	created;
	int	i;
	int	is_coder_missing;

	pthread_mutex_lock(&sim->log_mtx);
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
	{
		pthread_mutex_unlock(&sim->log_mtx);
		return (1);
	}
	created = create_coders_threads(sim);
	sim->start = now_ms();
	i = 0;
	while (i < sim->args.coders_count)
		sim->coders[i++].last_compile = sim->start;
	is_coder_missing = created < sim->args.coders_count;
	if (is_coder_missing != 0)
		sim->is_stopped = 1;
	pthread_mutex_unlock(&sim->log_mtx);
	i = 0;
	while (i < created)
		pthread_join(sim->coders[i++].thread, NULL);
	pthread_join(sim->monitor, NULL);
	return (is_coder_missing);
}
