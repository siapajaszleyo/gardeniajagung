CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra

calc4phyx: CALC4PHYX.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f calc4phyx

.PHONY: clean
