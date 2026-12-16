/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 20:32:46 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 19:35:22 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <unistd.h>

static int	check_burnout(t_sim *sim)
{
	int		i;
	t_coder	*c;
	long	last_compile;

	i = 0;
	while (i < sim->args.coders_count)
	{
		c = &sim->coders[i++];
		pthread_mutex_lock(&sim->progress_mtx);
		last_compile = c->last_compile;
		pthread_mutex_unlock(&sim->progress_mtx);
		if (now_ms() - last_compile >= sim->args.burnout_ms)
		{
			sim_stop(sim, c);
			return (1);
		}
	}
	return (0);
}

static int	check_all_coders_done(t_sim *sim)
{
	int	i;
	int	compile_count;

	i = 0;
	while (i < sim->args.coders_count)
	{
		pthread_mutex_lock(&sim->progress_mtx);
		compile_count = sim->coders[i++].compile_count;
		pthread_mutex_unlock(&sim->progress_mtx);
		if (compile_count < sim->args.compiles_required)
			return (0);
	}
	sim_stop(sim, NULL);
	return (1);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	while (!sim_is_stopped(sim))
	{
		if (check_burnout(sim) != 0)
			return (NULL);
		if (check_all_coders_done(sim) != 0)
			return (NULL);
		usleep(1000);
	}
	return (NULL);
}
