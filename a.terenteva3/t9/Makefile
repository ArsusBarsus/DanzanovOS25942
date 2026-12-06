CC = gcc

CFLAGS = -Wall

TARGET = test

all: $(TARGET)

$(TARGET): prog.c
	$(CC) $(CFLAGS) -o $(TARGET) prog.c

clean:
	rm -f $(TARGET)