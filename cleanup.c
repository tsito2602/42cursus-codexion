/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 15:19:31 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 16:57:40 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>
#include <stdlib.h>

void	free_dongles_and_coders(t_sim *sim)
{
	free(sim->dongles);
	free(sim->coders);
}

void	destroy_sim(t_sim *sim)
{
	pthread_mutex_destroy(&sim->dongles_mtx);
	pthread_mutex_destroy(&sim->progress_mtx);
	pthread_mutex_destroy(&sim->log_mtx);
	pthread_cond_destroy(&sim->dongles_cond);
	free_dongles_and_coders(sim);
}
