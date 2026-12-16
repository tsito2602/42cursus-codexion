/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/13 20:58:26 by tsito             #+#    #+#             */
/*   Updated: 2026/12/15 20:29:26 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

static void	print_usage(void)
{
	fprintf(stderr, "Error: invalid arguments\n");
	fprintf(stderr, "usage: ./codexion number_of_coders time_to_burnout ");
	fprintf(stderr, "time_to_compile time_to_debug time_to_refactor ");
	fprintf(stderr, "number_of_compiles_required dongle_cooldown scheduler\n");
}

int	main(int ac, char **av)
{
	t_args	args;
	t_sim	sim;

	if (parse_args(ac, av, &args) != 0)
	{
		print_usage();
		return (1);
	}
	if (init_sim(&sim, &args) != 0)
	{
		fprintf(stderr, "Error: failed to initialize simulation\n");
		return (1);
	}
	if (sim_run(&sim) != 0)
	{
		destroy_sim(&sim);
		fprintf(stderr, "Error: failed to create threads\n");
		return (1);
	}
	destroy_sim(&sim);
	return (0);
}
