CC = gcc

CFLAGS = -Wall

all: host test autotest

host: server.c
	$(CC) $(CFLAGS) -o host server.c -lsocket -lnsl

test: client.c
	$(CC) $(CFLAGS) -o test client.c -lsocket -lnsl

autotest: test.c
	$(CC) $(CFLAGS) -o autotest test.c -lsocket -lnsl

clean:
	rm -f $(TARGET)
