# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: tsito <tsito@student.42tokyo.jp>           +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/12/17 10:00:00 by tsito             #+#    #+#              #
#    Updated: 2026/12/17 10:00:00 by tsito            ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME		:= codexion

CFLAGS		:= -Wall -Wextra -Werror -pthread

INCDIR		:= .
OUTDIR		:= .out

SRCS		:= \
			cleanup.c \
			coder.c \
			dongle.c \
			heap.c \
			init.c \
			log.c \
			main.c \
			monitor.c \
			parse.c \
			sim.c \
			time.c
HEADERS		:= codexion.h
OBJS 		:= $(addprefix $(OUTDIR)/, $(SRCS:.c=.o))

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

$(OUTDIR)/%.o: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -I$(INCDIR) -c $< -o $@

clean:
	$(RM) -r $(OUTDIR)

fclean: clean
	$(RM) $(NAME)

re: fclean all

.PHONY: all clean fclean re
