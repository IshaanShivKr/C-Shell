# ------------------ Makefile ------------------

CC      := gcc
CFLAGS  := -std=c99 \
           -D_POSIX_C_SOURCE=200809L \
           -D_XOPEN_SOURCE=700 \
           -Wall -Wextra -Werror \
           -Wno-unused-parameter \
           -fno-asm \
           -Iinclude
SRCDIR  := src
SRC     := $(wildcard $(SRCDIR)/*.c)
TARGET  := shell.out

# Default target: compile all .c files directly into the final binary (no .o files)
all:
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

# Clean executable
clean:
	rm -f $(TARGET)

.PHONY: all clean
