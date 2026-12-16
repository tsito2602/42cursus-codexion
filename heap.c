/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 17:10:15 by tsito             #+#    #+#             */
/*   Updated: 2026/12/16 17:19:30 by tsito            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	is_served_before(t_request *a, t_request *b)
{
	if (a->priority != b->priority)
		return (a->priority < b->priority);
	if (a->coder_id % 2 != b->coder_id % 2)
		return (a->coder_id % 2 == 0);
	return (a->coder_id < b->coder_id);
}

static void	req_swap(t_request *a, t_request *b)
{
	t_request	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

/* Moves the top request down while a child is served before it. */
/* Children of cur are 2 * cur + 1 and 2 * cur + 2. */
static void	sift_down(t_heap *h)
{
	int			cur;
	int			left;
	int			right;
	int			earlier;
	t_request	*reqs;

	cur = 0;
	reqs = h->requests;
	while (1)
	{
		left = 2 * cur + 1;
		right = 2 * cur + 2;
		if (left >= h->count)
			break ;
		earlier = left;
		if (right < h->count && is_served_before(&reqs[right], &reqs[left]))
			earlier = right;
		if (is_served_before(&reqs[cur], &reqs[earlier]))
			break ;
		req_swap(&reqs[cur], &reqs[earlier]);
		cur = earlier;
	}
}

/* Adds req, then moves it up while it is served before its parent. */
/* Parent of cur is (cur - 1) / 2. Does nothing if the heap is full. */
void	heap_push(t_heap *h, t_request req)
{
	int			cur;
	int			parent;
	t_request	*reqs;

	if (h->count >= HEAP_MAX)
		return ;
	cur = h->count;
	reqs = h->requests;
	reqs[cur] = req;
	h->count++;
	while (cur > 0)
	{
		parent = (cur - 1) / 2;
		if (is_served_before(&reqs[parent], &reqs[cur]))
			break ;
		req_swap(&reqs[parent], &reqs[cur]);
		cur = parent;
	}
}

void	heap_remove(t_heap *h, int coder_id)
{
	int	i;
	int	parent;

	i = 0;
	while (i < h->count)
	{
		if (h->requests[i].coder_id == coder_id)
			break ;
		i++;
	}
	if (i == h->count)
		return ;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		req_swap(&h->requests[parent], &h->requests[i]);
		i = parent;
	}
	h->count--;
	h->requests[0] = h->requests[h->count];
	sift_down(h);
}
