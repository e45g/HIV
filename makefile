CC := gcc
CFLAGS := -Wall -Wextra -Wpedantic -lX11 -lm

SRCS := $(wildcard **/*.c) $(wildcard *.c)
TARGET := linx

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^
