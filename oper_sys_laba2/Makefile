CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11

all: server

server: server.c
	$(CC) $(CFLAGS) -o server server.c

clean:
	rm -f server

.PHONY: all clean