TARGET = ifj26

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g -Isrc

SRCS = $(wildcard src/*.c)
OBJS = $(SRCS:.c=.o)

build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@
check:
	cppcheck --enable=all --suppress=missingIncludeSystem src/
	clang-tidy src/*.c -- $(CFLAGS)

clean:
	rm -f src/*.o $(TARGET)

.PHONY: build check clean