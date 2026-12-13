/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/13 20:16:24 by tsito             #+#    #+#             */
/*   Updated: 2026/12/13 20:57:08 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <limits.h>
#include <string.h>

int static	parse_num(const char *s, long *out)
{
	long	n;
	int		i;

	if (*s == '\0')
		return (1);
	n = 0;
	i = 0;
	while (s[i])
	{
		if (s[i] < '0' || '9' < s[i])
			return (1);
		n = n * 10 + s[i] - '0';
		if (n > INT_MAX)
			return (1);
		i++;
	}
	*out = n;
	return (0);
}

int static	parse_scheduler(const char *s, int *is_edf)
{
	if (!strcmp(s, "fifo"))
		*is_edf = 0;
	else if (!strcmp(s, "edf"))
		*is_edf = 1;
	else
		return (1);
	return (0);
}

int	parse_args(int ac, char **av, t_args *args)
{
	long	nums[NUM_ARG_COUNT];
	int		i;

	if (ac != ARG_COUNT + 1)
		return (1);
	i = 0;
	while (i < NUM_ARG_COUNT)
	{
		if (parse_num(av[i + 1], &nums[i]))
			return (1);
		i++;
	}
	if (nums[0] < 1)
		return (1);
	args->coders_count = nums[0];
	args->burnout_ms = nums[1];
	args->compile_ms = nums[2];
	args->debug_ms = nums[3];
	args->refactor_ms = nums[4];
	args->compiles_required = nums[5];
	args->cooldown_ms = nums[6];
	if (parse_scheduler(av[ARG_COUNT], &args->is_edf))
		return (1);
	return (0);
}
