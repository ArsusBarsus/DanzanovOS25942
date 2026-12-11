CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = task25
SRC     = task25.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
