CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
COMMON_DIR = ../UnixSocket
COMMON_SOURCE = $(COMMON_DIR)/common.c
COMMON_HEADER = $(COMMON_DIR)/common.h
SERVER_SOURCES = server.c $(COMMON_DIR)/server_main.c $(COMMON_SOURCE)
CLIENT_SOURCES = $(COMMON_DIR)/client.c $(COMMON_SOURCE)

.PHONY: all clean
all: server client

server: $(SERVER_SOURCES) $(COMMON_HEADER) $(COMMON_DIR)/build.mk
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(COMMON_DIR) $(LDFLAGS) -o $@ $(SERVER_SOURCES) $(LDLIBS)

client: $(CLIENT_SOURCES) $(COMMON_HEADER) $(COMMON_DIR)/build.mk
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(COMMON_DIR) $(LDFLAGS) -o $@ $(CLIENT_SOURCES) $(LDLIBS)

clean:
	rm -f server client
