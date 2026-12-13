/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/13 20:04:48 by tsito             #+#    #+#             */
/*   Updated: 2026/12/13 20:56:20 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>

# define ARG_COUNT 8
# define NUM_ARG_COUNT 7

typedef struct s_args
{
	int		coders_count;
	long	burnout_ms;
	long	compile_ms;
	long	debug_ms;
	long	refactor_ms;
	int		compiles_required;
	long	cooldown_ms;
	int		is_edf;
}			t_args;

int			parse_args(int ac, char **av, t_args *args);

#endif
