all: 32_server 32_client

32_server: 32_server.c
	gcc 32_server.c -o 32_server -lsocket -lnsl -lrt -pthread

32_client: 32_client.c
	gcc 32_client.c -o 32_client -lsocket -lnsl
