/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 14:42:29 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 23:22:47 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>
#include <stdlib.h>

static int	init_dongles(t_sim *sim)
{
	int			i;
	t_dongle	*d;

	i = 0;
	while (i < sim->args.coders_count)
	{
		d = &sim->dongles[i];
		d->in_use = 0;
		d->available_at = 0;
		d->waiters.count = 0;
		if (pthread_mutex_init(&d->mtx, NULL) != 0)
			break ;
		if (pthread_cond_init(&d->cond, NULL) != 0)
		{
			pthread_mutex_destroy(&d->mtx);
			break ;
		}
		i++;
	}
	if (i == sim->args.coders_count)
		return (0);
	destroy_dongles(sim, i);
	return (1);
}

static void	init_coders(t_sim *sim)
{
	int		i;
	int		left;
	int		right;
	t_coder	*c;

	i = 0;
	while (i < sim->args.coders_count)
	{
		c = &sim->coders[i];
		c->id = i;
		left = i;
		right = (i + sim->args.coders_count - 1) % sim->args.coders_count;
		c->first = &sim->dongles[left];
		c->second = &sim->dongles[right];
		if (right < left)
		{
			c->first = &sim->dongles[right];
			c->second = &sim->dongles[left];
		}
		c->last_compile = 0;
		c->compile_count = 0;
		c->sim = sim;
		i++;
	}
}

static int	init_mtx(t_sim *sim)
{
	if (pthread_mutex_init(&sim->progress_mtx, NULL) != 0)
		return (1);
	if (pthread_mutex_init(&sim->log_mtx, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->progress_mtx);
		return (1);
	}
	return (0);
}

int	init_sim(t_sim *sim, t_args *args)
{
	sim->args = *args;
	sim->is_stopped = 0;
	sim->dongles = malloc(sizeof(t_dongle) * args->coders_count);
	sim->coders = malloc(sizeof(t_coder) * args->coders_count);
	if (!sim->dongles || !sim->coders || init_dongles(sim) != 0)
	{
		free_dongles_and_coders(sim);
		return (1);
	}
	if (init_mtx(sim) != 0)
	{
		destroy_dongles(sim, args->coders_count);
		free_dongles_and_coders(sim);
		return (1);
	}
	init_coders(sim);
	return (0);
}
