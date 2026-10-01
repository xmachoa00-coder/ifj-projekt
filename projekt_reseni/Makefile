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

build-check:
	

clean:
	rm -f src/*.o $(TARGET)

format:
	clang-format -i src/*.c src/*.h

format-check:
	clang-format --dry-run --Werror src/*.c src/*.h


.PHONY: build check clean format format-check

