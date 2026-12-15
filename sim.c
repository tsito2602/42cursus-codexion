/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 19:12:09 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 22:16:49 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

static void	broadcast_all_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.coders_count)
	{
		pthread_mutex_lock(&sim->dongles[i].mtx);
		pthread_cond_broadcast(&sim->dongles[i].cond);
		pthread_mutex_unlock(&sim->dongles[i].mtx);
		i++;
	}
}

int	sim_is_stopped(t_sim *sim)
{
	int	is_stopped;

	pthread_mutex_lock(&sim->state_mtx);
	is_stopped = sim->is_stopped;
	pthread_mutex_unlock(&sim->state_mtx);
	return (is_stopped);
}

int	sim_run(t_sim *sim)
{
	int		i;
	t_coder	*c;

	sim->start = now_ms();
	i = 0;
	while (i < sim->args.coders_count)
	{
		c = &sim->coders[i++];
		pthread_mutex_lock(&sim->state_mtx);
		c->last_compile = sim->start;
		pthread_mutex_unlock(&sim->state_mtx);
		pthread_create(&c->thread, NULL, coder_routine, c);
	}
	pthread_create(&sim->monitor, NULL, monitor_routine, sim);
	i = 0;
	while (i < sim->args.coders_count)
	{
		c = &sim->coders[i++];
		pthread_join(c->thread, NULL);
	}
	pthread_join(sim->monitor, NULL);
	return (0);
}

void	sim_stop(t_sim *sim, t_coder *burned)
{
	pthread_mutex_lock(&sim->log_mtx);
	pthread_mutex_lock(&sim->state_mtx);
	sim->is_stopped = 1;
	pthread_mutex_unlock(&sim->state_mtx);
	if (burned != NULL)
		printf("%ld %d %s\n", now_ms() - sim->start, burned->id + 1,
			"burned out");
	pthread_mutex_unlock(&sim->log_mtx);
	broadcast_all_dongles(sim);
}
