/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 23:25:57 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 22:37:06 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

void	log_print(t_coder *c, const char *msg)
{
	pthread_mutex_lock(&c->sim->log_mtx);
	if (!c->sim->is_stopped)
		printf("%ld %d %s\n", now_ms() - c->sim->start, c->id + 1, msg);
	pthread_mutex_unlock(&c->sim->log_mtx);
}
