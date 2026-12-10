CC = gcc

CFLAGS = -Wall

all: host test

host: server.c
	$(CC) $(CFLAGS) -o host server.c

test: client.c
	$(CC) $(CFLAGS) -o test client.c

clean:
	rm -f $(TARGET)
