/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 19:12:09 by tsito             #+#    #+#             */
/*   Updated: 2026/12/14 19:12:45 by tsito            ###   ########.fr       */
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
