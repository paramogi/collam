NAME	:= collam

CC		:= cc
CFLAGS	:= -std=c99 -pedantic -Wall -Wextra -Werror -g

SRCS	:= bump_allocator.c

OBJ_DIR	:= build
OBJS	:= $(addprefix $(OBJ_DIR)/, $(SRCS:.c=.o))

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

run: $(NAME)
	./$(NAME)

rerun: re run

.PHONY: all clean fclean re run rerun
