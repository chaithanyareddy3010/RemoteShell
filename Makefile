CC = gcc
CFLAGS = -Wall

.PHONY: all clean

all: server client

server: server.c colors.h
	$(CC) $(CFLAGS) -o server server.c

client: client.c colors.h
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f server client *.o
