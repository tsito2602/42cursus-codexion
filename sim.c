/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 19:12:09 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 20:26:58 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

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
	i = 0;
	while (i < sim->args.coders_count)
	{
		c = &sim->coders[i++];
		pthread_join(c->thread, NULL);
	}
	return (0);
}
