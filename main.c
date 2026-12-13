/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/13 20:58:26 by tsito             #+#    #+#             */
/*   Updated: 2026/12/13 21:15:15 by tsito            ###   ########.fr       */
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

	if (parse_args(ac, av, &args))
	{
		print_usage();
		return (1);
	}
	printf("number_of_coders: %d\n", args.coders_count);
	printf("time_to_burnout: %ld\n", args.burnout_ms);
	printf("time_to_compile: %ld\n", args.compile_ms);
	printf("time_to_debug: %ld\n", args.debug_ms);
	printf("time_to_refactor: %ld\n", args.refactor_ms);
	printf("number_of_compiles_required: %d\n", args.compiles_required);
	printf("dongle_cooldown: %ld\n", args.cooldown_ms);
	printf("scheduler: %d\n", args.is_edf);
	return (0);
}
