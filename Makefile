CC=cc
CFLAGS=-Wall -Wextra -O2

SRCDIR=src
BINDIR=bin

all: $(BINDIR) $(BINDIR)/server $(BINDIR)/client

$(BINDIR):
	mkdir -p $(BINDIR)

$(BINDIR)/server: $(SRCDIR)/server.c $(SRCDIR)/framing.c $(SRCDIR)/protocol.c
	$(CC) $(CFLAGS) -o $(BINDIR)/server $(SRCDIR)/server.c $(SRCDIR)/framing.c $(SRCDIR)/protocol.c

$(BINDIR)/client: $(SRCDIR)/client.c $(SRCDIR)/framing.c $(SRCDIR)/protocol.c
	$(CC) $(CFLAGS) -o $(BINDIR)/client $(SRCDIR)/client.c $(SRCDIR)/framing.c $(SRCDIR)/protocol.c

clean:
	rm -rf $(BINDIR) rpc.sock

