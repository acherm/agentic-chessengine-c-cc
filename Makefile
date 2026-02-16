CC = gcc
CFLAGS = -O3 -march=native -flto -Wall -Wextra -Wno-unused-parameter
LDFLAGS = -lm -flto

SRC_DIR = src
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/bitboard.c \
       $(SRC_DIR)/board.c \
       $(SRC_DIR)/movegen.c \
       $(SRC_DIR)/evaluate.c \
       $(SRC_DIR)/search.c \
       $(SRC_DIR)/tt.c \
       $(SRC_DIR)/movorder.c \
       $(SRC_DIR)/timeman.c \
       $(SRC_DIR)/uci.c \
       $(SRC_DIR)/see.c

OBJS = $(SRCS:.c=.o)
TARGET = purec

.PHONY: all clean debug

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

debug: CFLAGS = -g -O0 -Wall -Wextra -Wno-unused-parameter -DDEBUG -fsanitize=address,undefined
debug: LDFLAGS = -lm -fsanitize=address,undefined
debug: $(TARGET)

clean:
	rm -f $(TARGET) $(OBJS)
