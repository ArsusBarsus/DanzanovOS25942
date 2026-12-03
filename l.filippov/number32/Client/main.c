#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define SOCK_PATH "/tmp/socket.sock"

int main(int argc, char *argv[]) {
    int client_fd;
    struct sockaddr_un add;
    char buffer[100];

    memset(&add, 0, sizeof(add));
    add.sun_family = AF_UNIX;
    strcpy(add.sun_path, SOCK_PATH);

    client_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (client_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    if (connect(client_fd, (struct sockaddr *) &add, sizeof(add)) == -1) {
        perror("connect");
        close(client_fd);
        exit(EXIT_FAILURE);
    }

    // write(client_fd, "Client_1: ", 10);


    for (int i = 1; i < 10000; i++) {
        // if (i%10) printf("%d ", i);
        if (write(client_fd, "aA", 2) == -1) {
            perror("write");
            close(client_fd);
            exit(EXIT_FAILURE);
        }
    }
    write(client_fd, "\n", 1);

    close(client_fd);
    return 0;
}
