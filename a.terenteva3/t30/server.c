#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define DEFAULT_SOCKET_PATH "/tmp/t30_terenteva.sock"
#define BUF_SIZE 4096

static volatile sig_atomic_t stop_flag = 0;

static void handle_stop(int sig) {
    (void)sig;
    stop_flag = 1;
}

static const char *get_socket_path(void) {
    const char *env = getenv("TASK30_SOCKET");
    return (env != NULL && env[0] != '\0') ? env : DEFAULT_SOCKET_PATH;
}

static int write_all(int fd, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n == -1) {
            if (errno == EINTR) {
                if (stop_flag) {
                    return -1;
                }
                continue;
            }
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

int main(void) {
    const char *socket_path = get_socket_path();
    int server_fd = -1;
    int client_fd = -1;
    struct sockaddr_un addr;
    struct sigaction sa;
    char buf[BUF_SIZE];
    ssize_t bytes_read;
    ssize_t i;
    int exit_code = EXIT_SUCCESS;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_stop;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    if (unlink(socket_path) == -1 && errno != ENOENT) {
        perror("unlink");
        close(server_fd);
        return EXIT_FAILURE;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    if (strlen(socket_path) >= sizeof(addr.sun_path)) {
        fprintf(stderr, "Socket path too long: %s\n", socket_path);
        close(server_fd);
        return EXIT_FAILURE;
    }
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 5) == -1) {
        perror("listen");
        close(server_fd);
        unlink(socket_path);
        return EXIT_FAILURE;
    }

    while (!stop_flag) {
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            exit_code = EXIT_FAILURE;
            break;
        }
        break;
    }

    if (client_fd != -1) {
        while (!stop_flag) {
            bytes_read = read(client_fd, buf, sizeof(buf));
            if (bytes_read == -1) {
                if (errno == EINTR) {
                    continue;
                }
                perror("read");
                exit_code = EXIT_FAILURE;
                break;
            }
            if (bytes_read == 0) {
                break;
            }

            for (i = 0; i < bytes_read; ++i) {
                buf[i] = (char)toupper((unsigned char)buf[i]);
            }

            if (write_all(STDOUT_FILENO, buf, (size_t)bytes_read) == -1) {
                if (!stop_flag) {
                    perror("write");
                    exit_code = EXIT_FAILURE;
                }
                break;
            }
        }
        close(client_fd);
    }

    close(server_fd);
    unlink(socket_path);

    return exit_code;
}
