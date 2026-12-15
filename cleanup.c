/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 15:19:31 by tsito             #+#    #+#             */
/*   Updated: 2026/12/14 16:01:18 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>
#include <stdlib.h>

void	destroy_dongles(t_sim *sim, int n)
{
	int			i;
	t_dongle	*d;

	i = 0;
	while (i < n)
	{
		d = &sim->dongles[i++];
		pthread_mutex_destroy(&d->mtx);
		pthread_cond_destroy(&d->cond);
	}
}

void	free_dongles_and_coders(t_sim *sim)
{
	free(sim->dongles);
	free(sim->coders);
}

void	destroy_sim(t_sim *sim)
{
	destroy_dongles(sim, sim->args.coders_count);
	pthread_mutex_destroy(&sim->progress_mtx);
	pthread_mutex_destroy(&sim->log_mtx);
	free_dongles_and_coders(sim);
}
