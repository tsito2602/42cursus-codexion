/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 23:25:57 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 00:58:17 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

void	log_print(t_coder *c, const char *msg)
{
	pthread_mutex_lock(&c->sim->log_mtx);
	if (!sim_is_stopped(c->sim))
		printf("%ld %d %s\n", now_ms() - c->sim->start, c->id + 1, msg);
	pthread_mutex_unlock(&c->sim->log_mtx);
}
