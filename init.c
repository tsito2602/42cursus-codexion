/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 14:42:29 by tsito             #+#    #+#             */
/*   Updated: 2026/12/14 19:18:45 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>
#include <stdlib.h>

static int	init_dongle(t_dongle *d)
{
	if (pthread_mutex_init(&d->mtx, NULL) != 0)
		return (1);
	if (pthread_cond_init(&d->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&d->mtx);
		return (1);
	}
	d->in_use = 0;
	d->available_at = 0;
	d->next_ticket = 0;
	d->waiters.count = 0;
	return (0);
}

static int	init_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.coders_count)
	{
		if (init_dongle(&sim->dongles[i]) != 0)
		{
			destroy_dongles(sim, i);
			return (1);
		}
		i++;
	}
	return (0);
}

static void	init_coder(t_sim *sim, int i)
{
	t_coder	*c;
	int		left;
	int		right;

	c = &sim->coders[i];
	c->id = i;
	left = i;
	right = (i + 1) % sim->args.coders_count;
	if (left < right)
	{
		c->first = &sim->dongles[left];
		c->second = &sim->dongles[right];
	}
	else
	{
		c->first = &sim->dongles[right];
		c->second = &sim->dongles[left];
	}
	c->last_compile = 0;
	c->compile_count = 0;
	c->sim = sim;
}

static void	init_coders(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.coders_count)
		init_coder(sim, i++);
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
	if (pthread_mutex_init(&sim->progress_mtx, NULL) != 0)
	{
		destroy_dongles(sim, sim->args.coders_count);
		free_dongles_and_coders(sim);
		return (1);
	}
	if (pthread_mutex_init(&sim->log_mtx, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->progress_mtx);
		destroy_dongles(sim, sim->args.coders_count);
		free_dongles_and_coders(sim);
		return (1);
	}
	init_coders(sim);
	return (0);
}
