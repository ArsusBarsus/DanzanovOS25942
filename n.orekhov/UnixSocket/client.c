
#include "common.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

static int send_text(int connection)
{
    unsigned char buffer[4096];
    for (;;) {
        ssize_t count = read_retry(STDIN_FILENO, buffer, sizeof(buffer));
        if (count == -1) {
            perror("read stdin");
            return EXIT_FAILURE;
        }
        if (count == 0) {
            return EXIT_SUCCESS;
        }
        if (write_all(connection, buffer, (size_t)count) == -1) {
            perror("write socket");
            return EXIT_FAILURE;
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s путь_к_сокету\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct sockaddr_un address;
    if (make_socket_address(&address, argv[1]) == -1) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    int connection = socket(AF_UNIX, SOCK_STREAM, 0);
    if (connection == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }
    if (connect(connection, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        close(connection);
        return EXIT_FAILURE;
    }

    int result = send_text(connection);
    close(connection);
    return result;
}
