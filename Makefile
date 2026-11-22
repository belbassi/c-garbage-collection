CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2

.PHONY: all run clean

all: gc_demo

gc_demo: main.c gc.c gc.h
	$(CC) $(CFLAGS) main.c gc.c -o $@

run: gc_demo
	./gc_demo

clean:
	rm -f gc_demo
