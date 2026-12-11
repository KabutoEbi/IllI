CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
INSTALL ?= install

.PHONY: all test install uninstall clean

all: illi

illi: illi.c
	$(CC) $(CFLAGS) -o $@ $<

test: illi
	sh test_illi.sh

install: illi
	$(INSTALL) -d "$(DESTDIR)$(BINDIR)"
	$(INSTALL) -m 755 illi "$(DESTDIR)$(BINDIR)/illi"

uninstall:
	$(RM) "$(DESTDIR)$(BINDIR)/illi"

clean:
	$(RM) illi
