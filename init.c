/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 14:42:29 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 16:59:31 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>
#include <stdlib.h>

static void	init_dongles(t_sim *sim)
{
	int			i;
	t_dongle	*d;

	i = 0;
	while (i < sim->args.coders_count)
	{
		d = &sim->dongles[i++];
		d->in_use = 0;
		d->available_at = 0;
		d->waiters.count = 0;
	}
}

static void	init_coders(t_sim *sim)
{
	int		i;
	t_coder	*c;
	int		coders_count;

	i = 0;
	coders_count = sim->args.coders_count;
	while (i < coders_count)
	{
		c = &sim->coders[i];
		c->id = i;
		c->left = &sim->dongles[i];
		c->right = &sim->dongles[(i + coders_count - 1) % coders_count];
		c->last_compile = 0;
		c->compile_count = 0;
		c->sim = sim;
		i++;
	}
}

static int	init_mtx(t_sim *sim)
{
	if (pthread_mutex_init(&sim->dongles_mtx, NULL) != 0)
	{
		free_dongles_and_coders(sim);
		return (1);
	}
	if (pthread_mutex_init(&sim->progress_mtx, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->dongles_mtx);
		free_dongles_and_coders(sim);
		return (1);
	}
	if (pthread_mutex_init(&sim->log_mtx, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->dongles_mtx);
		pthread_mutex_destroy(&sim->progress_mtx);
		free_dongles_and_coders(sim);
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
	if (!sim->dongles || !sim->coders)
	{
		free_dongles_and_coders(sim);
		return (1);
	}
	if (init_mtx(sim) != 0)
		return (1);
	if (pthread_cond_init(&sim->dongles_cond, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->dongles_mtx);
		pthread_mutex_destroy(&sim->progress_mtx);
		pthread_mutex_destroy(&sim->log_mtx);
		free_dongles_and_coders(sim);
		return (1);
	}
	init_dongles(sim);
	init_coders(sim);
	return (0);
}
