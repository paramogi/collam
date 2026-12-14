NAME	:= midalloc

CC		:= cc
CFLAGS	:= -Wall -Wextra -Werror -g

SRCS	:= bump_allocator.c

OBJS	:= $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

run:
	./$(NAME)

.PHONY: all clean fclean re run
