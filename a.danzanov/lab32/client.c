// Использую клиент из 31 задачи

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define DEFAULT_SOCK "/tmp/uds_lab31.sock"
#define BUF_SIZE 512

int main(int argc, char *argv[]) {
    const char *sock_path = DEFAULT_SOCK;
    const char *msg = NULL;

    if (argc >= 2) {
        msg = argv[1];
    }
    if (argc >= 3) {
        sock_path = argv[2];
    }

    int sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, sock_path, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        close(sock_fd);
        return 1;
    }

    if (msg != NULL) {
        size_t len = strlen(msg);
        if (len > 0 && write(sock_fd, msg, len) == -1) {
            perror("write");
            close(sock_fd);
            return 1;
        }
        if (len == 0 || msg[len - 1] != '\n') {
            write(sock_fd, "\n", 1);
        }
    } else {
        char buf[BUF_SIZE];
        ssize_t n;
        while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
            if (write(sock_fd, buf, (size_t)n) == -1) {
                perror("write");
                close(sock_fd);
                return 1;
            }
        }
    }

    close(sock_fd);
    return 0;
}
