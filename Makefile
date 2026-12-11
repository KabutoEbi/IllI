CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

.PHONY: all test clean

all: illi

illi: illi.c
	$(CC) $(CFLAGS) -o $@ $<

test: illi
	sh test_illi.sh

clean:
	$(RM) illi
