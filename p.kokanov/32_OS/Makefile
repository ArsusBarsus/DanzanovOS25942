CC = gcc

CFLAGS = -Wall

all: host test autotest

host: server.c
	$(CC) $(CFLAGS) -o host server.c

test: client.c
	$(CC) $(CFLAGS) -o test client.c

autotest: test.c
	$(CC) $(CFLAGS) -o autotest test.c

clean:
	rm -f $(TARGET)
