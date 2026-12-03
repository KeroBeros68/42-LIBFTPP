.SILENT:
.ONESHELL:
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c

# **************************************************************************** #
#                                   COLORS                                     #
# **************************************************************************** #

GREEN   := \033[0;32m
RED     := \033[0;31m
YELLOW  := \033[0;33m
BLUE    := \033[0;34m
MAGENTA := \033[0;35m
CYAN    := \033[0;36m
RESET   := \033[0m

ECHO    := echo -e

# **************************************************************************** #
#                                  VARIABLES                                   #
# **************************************************************************** #

# Output Name
NAME = libftpp.a

# Directories
OBJ_DIR = Obj

DATA = \
		data_buffer.cpp

DESIGN_PATTERNS = \
		memento.cpp

IOSTREAM = \
		thread_safe_iostream.cpp

THREADING = \
		thread.cpp \
		worker_pool.cpp \
		persistent_worker.cpp

NETWORK = \
		message.cpp \
		socket_utils.cpp \
		client.cpp \
		server.cpp

MATHEMATICS = \
		ivector2.cpp \
		ivector3.cpp \
		random_2D_coordinate_generator.cpp \
		perlin_noise_2D.cpp

SRCS =	$(addprefix data_structures/,$(DATA)) \
		$(addprefix design_patterns/,$(DESIGN_PATTERNS)) \
		$(addprefix iostream/,$(IOSTREAM)) \
		$(addprefix threading/,$(THREADING)) \
		$(addprefix network/,$(NETWORK)) \
		$(addprefix mathematics/,$(MATHEMATICS))

vpath %.cpp data_structures:design_patterns:iostream:threading:network:mathematics

INCLUDES =

# Compilation
CC = c++
CFLAGS = -Wall -Werror -Wextra -std=c++23 -pthread

# Object name
OBJS = $(addprefix $(OBJ_DIR)/, $(notdir $(SRCS:.cpp=.o)))

#
TOTAL := $(words $(OBJS))
CURRENT := 0

# **************************************************************************** #
#									.PHONY									   #
# **************************************************************************** #

.PHONY: clean fclean re bonus

.DEFAULT_GOAL := all

# **************************************************************************** #
#									Help								  	   #
# **************************************************************************** #

# Show available make commands.
help:
	$(ECHO) "$(YELLOW)Available commands:$(RESET)"
	$(ECHO) ""

# **************************************************************************** #
#									Rules									   #
# **************************************************************************** #

all: $(NAME)

$(NAME): $(OBJS)
	$(ECHO) "$(CYAN)Création de la bibliothèque $(NAME)...$(RESET) "
	if ar -rcs $@ $(OBJS) 2>/dev/null; then \
		$(ECHO) "$(GREEN)✓$(RESET)"; \
	else \
		$(ECHO) "$(RED)✗$(RESET)"; \
		ar -rcs $@ $(OBJS); \
	fi

$(OBJ_DIR)/%.o: %.cpp $(INCLUDES) | $(OBJ_DIR)
	$(eval CURRENT=$(shell $(ECHO) $$(($(CURRENT)+1))))
	printf "$(CYAN)[%2d/%2d]$(RESET) %-30s " $(CURRENT) $(TOTAL) $(notdir $<)
	if $(CC) $(CFLAGS) -c $< -o $@ 2>/dev/null; then \
		$(ECHO) "$(GREEN)✓$(RESET)"; \
	else \
		$(ECHO) "$(RED)✗$(RESET)"; \
		$(CC) $(CFLAGS) -c $< -o $@; \
	fi

$(OBJ_DIR):
	$(ECHO) "$(CYAN)Création du répertoire $(OBJ_DIR)...$(RESET) "
	if mkdir -p $(OBJ_DIR) 2>/dev/null; then \
		$(ECHO) "$(GREEN)✓$(RESET)"; \
	else \
		$(ECHO) "$(RED)✗$(RESET)"; \
		mkdir -p $(OBJ_DIR); \
	fi

bonus: re

clean:
	$(ECHO) "$(CYAN)Suppression de $(OBJ_DIR)...$(RESET) "
	if [ -d "$(OBJ_DIR)" ]; then \
		$(RM) -rf $(OBJ_DIR) && \
		$(ECHO) "$(GREEN)✓ Fichiers objets supprimés$(RESET)"; \
	else \
		$(ECHO) "$(YELLOW)⚠ Rien à nettoyer$(RESET)"; \
	fi

fclean: clean
	$(ECHO) "$(CYAN)Suppression de $(NAME)...$(RESET) "
	if rm $(NAME) 2>/dev/null; then \
		$(ECHO) "$(GREEN)✓$(RESET)"; \
	else \
		$(ECHO) "$(YELLOW)⚠ Déjà supprimée$(RESET)"; \
	fi

re: fclean all

