CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -D_REENTRANT
LDLIBS  = -lsocket -lnsl -lrt -lpthread

all: server client

server: server.c
	$(CC) $(CFLAGS) -o server server.c $(LDLIBS)

client: client.c
	$(CC) $(CFLAGS) -o client client.c $(LDLIBS)

clean:
	rm -f server client socket32 *.o

.PHONY: all clean
