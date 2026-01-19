CC=cc
CFLAGS=-Wall -Wextra -O2

all: server client

server: server.c framing.c protocol.c
	$(CC) $(CFLAGS) -o server server.c framing.c protocol.c

client: client.c framing.c protocol.c
	$(CC) $(CFLAGS) -o client client.c framing.c protocol.c

clean:
	rm -f server client rpc.sock

