CC = gcc
CFLAGS = -std=gnu11 -Wall

NATS_PREFIX := $(shell brew --prefix cnats 2>/dev/null)
ifneq ($(NATS_PREFIX),)
NATS_FLAGS = -I$(NATS_PREFIX)/include -L$(NATS_PREFIX)/lib -lnats
else
NATS_FLAGS = $(shell pkg-config --cflags --libs libnats 2>/dev/null || echo -lnats)
endif

all: main node

main: main.c
	$(CC) $(CFLAGS) $< -o $@ $(NATS_FLAGS)

node: node.c
	$(CC) $(CFLAGS) $< -o $@ $(NATS_FLAGS)

clean:
	rm -f main node

.PHONY: all clean
