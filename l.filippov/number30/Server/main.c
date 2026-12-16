
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdio.h>
#include <stdlib.h>

#define SOCK_PATH "/tmp/socket.sock"

void upscale (char *str) {
    if (str == NULL) {
        return;
    }
    for (size_t i = 0; str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}


int main() {

    int server_fd;  /// end point
    int client_fd;  /// client socket {ID?}

    struct sockaddr_un add; /// socket struct
    memset(&add, 0, sizeof(add));
    add.sun_family = AF_UNIX;


    char buffer[100];
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0); /// create socker

    unlink(SOCK_PATH); /// check is socet free

    strcpy(add.sun_path, SOCK_PATH);

    bind(server_fd, (struct sockaddr *) &add, sizeof(add)); /// link socket to file

    listen(server_fd, 5); /// make status of socket with queue 5 client, and wait client

    client_fd = accept(server_fd, NULL, NULL);  /// get clietn and create scoket

    int size = read(client_fd, buffer, sizeof(buffer)); /// get msg

        if (size > 0) {
            buffer[size] = '\0';
            upscale(buffer);
            printf("%s\n", buffer);
        }


    return 0;
}