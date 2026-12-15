/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 23:10:05 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 14:58:24 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	coder_compile(t_coder *c)
{
	if (dongle_take(c, c->first) != 0)
		return (1);
	log_print(c, "has taken a dongle");
	if (dongle_take(c, c->second) != 0)
	{
		dongle_release(c, c->first);
		return (1);
	}
	log_print(c, "has taken a dongle");
	pthread_mutex_lock(&c->sim->progress_mtx);
	c->last_compile = now_ms();
	pthread_mutex_unlock(&c->sim->progress_mtx);
	log_print(c, "is compiling");
	sleep_ms(c->sim, c->sim->args.compile_ms);
	dongle_release(c, c->second);
	dongle_release(c, c->first);
	if (sim_is_stopped(c->sim))
		return (1);
	pthread_mutex_lock(&c->sim->progress_mtx);
	c->compile_count++;
	pthread_mutex_unlock(&c->sim->progress_mtx);
	return (0);
}

static void	coder_debug(t_coder *c)
{
	log_print(c, "is debugging");
	sleep_ms(c->sim, c->sim->args.debug_ms);
}

static void	coder_refactor(t_coder *c)
{
	log_print(c, "is refactoring");
	sleep_ms(c->sim, c->sim->args.refactor_ms);
}

void	*coder_routine(void *arg)
{
	t_coder	*c;

	c = (t_coder *)arg;
	while (!sim_is_stopped(c->sim))
	{
		if (coder_compile(c) != 0)
			break ;
		coder_debug(c);
		coder_refactor(c);
	}
	return (NULL);
}
