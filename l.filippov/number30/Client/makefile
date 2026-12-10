CXX = gcc
TARGET = main


all: $(TARGET)

$(TARGET): main.c
	$(CXX) main.c -o $(TARGET) -lsocket -lnsl

clean:
	rm -f $(TARGET)
