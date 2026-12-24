CC = gcc
CFLAGS = -Wall

all: server client

server: server.c
	LIBS=""; if [ "`uname -s`" = "SunOS" ]; then LIBS="-lsocket -lnsl"; fi; $(CC) $(CFLAGS) -o server server.c $$LIBS

client: client.c
	LIBS=""; if [ "`uname -s`" = "SunOS" ]; then LIBS="-lsocket -lnsl"; fi; $(CC) $(CFLAGS) -o client client.c $$LIBS

clean:
	rm -f server client
