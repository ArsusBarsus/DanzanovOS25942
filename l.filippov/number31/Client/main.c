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


    for (int i = 1; i < argc; i++) {
        if (write(client_fd, argv[i], strlen(argv[i])) == -1) {
            perror("write");
            close(client_fd);
            exit(EXIT_FAILURE);
        }
        if (i < argc - 1) {
            write(client_fd, " ", 1);
        }
    }
    write(client_fd, "\n", 1);

    // int size;
    // while ((size = read(STDIN_FILENO, buffer, sizeof(buffer))) > 0) {
    //     if (write(client_fd, buffer, size) == -1) {
    //         perror("write");
    //         break;
    //     }
    // }

    close(client_fd);
    return 0;
}
