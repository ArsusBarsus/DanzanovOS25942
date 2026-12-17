CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = task17
SRC     = task17.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
