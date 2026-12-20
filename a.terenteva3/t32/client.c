#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define DEFAULT_SOCKET_PATH "/tmp/t32_terenteva.sock"
#define BUF_SIZE 4096

static const char *get_socket_path(void) {
    const char *env = getenv("TASK32_SOCKET");
    return (env != NULL && env[0] != '\0') ? env : DEFAULT_SOCKET_PATH;
}

static int write_all(int fd, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    const char *socket_path = get_socket_path();
    int sock_fd;
    struct sockaddr_un addr;
    char buf[BUF_SIZE];
    ssize_t bytes_read;
    int i;

    signal(SIGPIPE, SIG_IGN);

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    if (strlen(socket_path) >= sizeof(addr.sun_path)) {
        fprintf(stderr, "Socket path too long: %s\n", socket_path);
        close(sock_fd);
        return EXIT_FAILURE;
    }
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    while (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        if (errno == EINTR) {
            continue;
        }
        perror("connect");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    if (argc > 1) {
        for (i = 1; i < argc; ++i) {
            if (i > 1 && write_all(sock_fd, " ", 1) == -1) {
                perror("write");
                close(sock_fd);
                return EXIT_FAILURE;
            }
            if (write_all(sock_fd, argv[i], strlen(argv[i])) == -1) {
                perror("write");
                close(sock_fd);
                return EXIT_FAILURE;
            }
        }
        if (write_all(sock_fd, "\n", 1) == -1) {
            perror("write");
            close(sock_fd);
            return EXIT_FAILURE;
        }
    } else {
        while (1) {
            bytes_read = read(STDIN_FILENO, buf, sizeof(buf));
            if (bytes_read == -1) {
                if (errno == EINTR) {
                    continue;
                }
                perror("read");
                close(sock_fd);
                return EXIT_FAILURE;
            }
            if (bytes_read == 0) {
                break;
            }
            if (write_all(sock_fd, buf, (size_t)bytes_read) == -1) {
                perror("write");
                close(sock_fd);
                return EXIT_FAILURE;
            }
        }
    }

    close(sock_fd);
    return EXIT_SUCCESS;
}
