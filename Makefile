# --- TARGET NAMES ---
NAME        = libcrest.a
EXAMPLE_BIN = example_server

# --- DIRECTORIES ---
SRC_DIR     = src
LIBS_DIR    = src/libs
CDICT_DIR   = $(LIBS_DIR)/c_dict

# --- COMPILER & FLAGS ---
CC          = gcc
CFLAGS      = -Wall -Wextra -g -O3

# --- INCLUDES ---
INCLUDES    = -I$(SRC_DIR)/server \
              -I$(SRC_DIR)/exception \
              -I$(SRC_DIR)/request \
              -I$(CDICT_DIR)/src

# --- LIBRARIES ---
LIBS_FLAGS  = -L$(CDICT_DIR) -lcdict

# --- SOURCES ---
SRCS        = $(SRC_DIR)/server/server.c \
              $(SRC_DIR)/exception/exception.c \
              $(SRC_DIR)/request/request.c

OBJS        = $(SRCS:.c=.o)

# =========================================================================
# RULES
# =========================================================================

all: $(NAME)

cdict:
	@echo ">> Building dependency: c_dict..."
	@$(MAKE) -C $(CDICT_DIR) lib

$(NAME): cdict $(OBJS)
	@echo ">> Packaging framework: $(NAME)..."
	ar rcs $(NAME) $(OBJS)
	@echo ">> Success: $(NAME) created."

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

example: $(NAME) examples/examples.c
	@echo ">> Building example application..."
	$(CC) examples/examples.c -o $(EXAMPLE_BIN) \
	$(INCLUDES) \
	-L. -lcrest \
	$(LIBS_FLAGS)
	@echo ">> Ready to run: ./$(EXAMPLE_BIN)"

# --- CLEANING RULES ---

clean:
	@echo ">> Cleaning object files..."
	rm -f $(OBJS)
	@# c_dict içindeki clean komutunu da çağırır
	@$(MAKE) -C $(CDICT_DIR) clean

fclean: clean
	@echo ">> Removing binaries..."
	rm -f $(NAME) $(EXAMPLE_BIN)
	rm -f $(CDICT_DIR)/libcdict.a

re: fclean all

.PHONY: all clean fclean re cdict example