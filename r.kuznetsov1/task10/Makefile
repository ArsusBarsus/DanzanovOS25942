CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = task10
SRC     = task10.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
