/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 23:10:05 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 19:02:12 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	coder_compile(t_coder *c)
{
	pthread_mutex_t	*mtx;

	if (c->left == c->right)
	{
		log_print(c, "has taken a dongle");
		sleep_ms(c->sim, c->sim->args.burnout_ms);
		return (1);
	}
	mtx = &c->sim->progress_mtx;
	if (dongles_take(c) != 0)
		return (1);
	log_print(c, "has taken a dongle");
	log_print(c, "has taken a dongle");
	pthread_mutex_lock(mtx);
	c->last_compile = now_ms();
	pthread_mutex_unlock(mtx);
	log_print(c, "is compiling");
	sleep_ms(c->sim, c->sim->args.compile_ms);
	dongles_release(c);
	if (sim_is_stopped(c->sim))
		return (1);
	pthread_mutex_lock(mtx);
	c->compile_count++;
	pthread_mutex_unlock(mtx);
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
