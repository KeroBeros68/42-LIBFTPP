.SILENT:
.ONESHELL:
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c

# Parallel build: one job per CPU core (nproc on Linux, sysctl on macOS).
# --output-sync keeps the output of each target together.
NPROC := $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 1)
MAKEFLAGS += -j$(NPROC) --output-sync=target --no-print-directory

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

# Compilation
CC = c++
CFLAGS = -Wall -Werror -Wextra -std=c++17 -pthread
# -MMD writes Obj/x.d, the list of headers x.o depends on, so that editing
# a header rebuilds every object including it. -MP keeps make from failing
# when a header is deleted.
DEPFLAGS = -MMD -MP

# Object name
OBJS = $(addprefix $(OBJ_DIR)/, $(notdir $(SRCS:.cpp=.o)))
DEPS = $(OBJS:.o=.d)

#
TOTAL := $(words $(OBJS))
CURRENT := 0

# **************************************************************************** #
#									.PHONY									   #
# **************************************************************************** #

.PHONY: all help clean fclean re

.DEFAULT_GOAL := all

# **************************************************************************** #
#									Help								  	   #
# **************************************************************************** #

# Show available make commands.
help:
	$(ECHO) "$(YELLOW)Available commands:$(RESET)"
	$(ECHO) "  $(CYAN)make$(RESET) / $(CYAN)make all$(RESET)  build $(NAME), $(NPROC) jobs in parallel"
	$(ECHO) "  $(CYAN)make clean$(RESET)       delete the object files ($(OBJ_DIR)/)"
	$(ECHO) "  $(CYAN)make fclean$(RESET)      delete the object files and $(NAME)"
	$(ECHO) "  $(CYAN)make re$(RESET)          fclean, then all"
	$(ECHO) "  $(CYAN)make help$(RESET)        show this message"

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

# Compiles once and prints the whole line at the end, so that the lines of
# parallel jobs never mix; on failure, the compiler's errors follow.
$(OBJ_DIR)/%.o: %.cpp | $(OBJ_DIR)
	$(eval CURRENT=$(shell $(ECHO) $$(($(CURRENT)+1))))
	if output=$$($(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@ 2>&1); then \
		printf "$(CYAN)[%2d/%2d]$(RESET) %-36s $(GREEN)✓$(RESET)\n" $(CURRENT) $(TOTAL) $(notdir $<); \
	else \
		printf "$(CYAN)[%2d/%2d]$(RESET) %-36s $(RED)✗$(RESET)\n%s\n" $(CURRENT) $(TOTAL) $(notdir $<) "$$output"; \
		exit 1; \
	fi

$(OBJ_DIR):
	$(ECHO) "$(CYAN)Création du répertoire $(OBJ_DIR)...$(RESET) "
	if mkdir -p $(OBJ_DIR) 2>/dev/null; then \
		$(ECHO) "$(GREEN)✓$(RESET)"; \
	else \
		$(ECHO) "$(RED)✗$(RESET)"; \
		mkdir -p $(OBJ_DIR); \
	fi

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

# Sequential on purpose: in parallel, fclean could delete what all builds.
re:
	$(MAKE) fclean
	$(MAKE) all

# Header dependencies written by -MMD; missing on the first build.
-include $(DEPS)

