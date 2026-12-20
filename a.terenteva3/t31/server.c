#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define DEFAULT_SOCKET_PATH "/tmp/t31_terenteva.sock"
#define BUF_SIZE 4096
#define INITIAL_CAP 16

static volatile sig_atomic_t stop_flag = 0;

static void handle_stop(int sig) {
    (void)sig;
    stop_flag = 1;
}

static const char *get_socket_path(void) {
    const char *env = getenv("TASK31_SOCKET");
    return (env != NULL && env[0] != '\0') ? env : DEFAULT_SOCKET_PATH;
}

static int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        return -1;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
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

static int add_pollfd(struct pollfd **fds, nfds_t *nfds, size_t *cap, int fd) {
    if ((size_t)(*nfds) >= *cap) {
        size_t new_cap = (*cap) * 2;
        struct pollfd *tmp = (struct pollfd *)realloc(*fds, new_cap * sizeof(struct pollfd));
        if (tmp == NULL) {
            return -1;
        }
        *fds = tmp;
        *cap = new_cap;
    }
    (*fds)[*nfds].fd = fd;
    (*fds)[*nfds].events = POLLIN;
    (*fds)[*nfds].revents = 0;
    (*nfds)++;
    return 0;
}

static void remove_client(struct pollfd *fds, nfds_t *nfds, nfds_t index) {
    close(fds[index].fd);
    fds[index] = fds[*nfds - 1];
    (*nfds)--;
}

int main(void) {
    const char *socket_path = get_socket_path();
    int server_fd = -1;
    struct sockaddr_un addr;
    struct sigaction sa;
    struct pollfd *fds = NULL;
    nfds_t nfds = 0;
    size_t cap = INITIAL_CAP;
    char buf[BUF_SIZE];
    nfds_t i;
    ssize_t j;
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

    if (listen(server_fd, 128) == -1) {
        perror("listen");
        close(server_fd);
        unlink(socket_path);
        return EXIT_FAILURE;
    }

    if (set_nonblocking(server_fd) == -1) {
        perror("fcntl O_NONBLOCK");
        close(server_fd);
        unlink(socket_path);
        return EXIT_FAILURE;
    }

    fds = (struct pollfd *)malloc(cap * sizeof(struct pollfd));
    if (fds == NULL) {
        perror("malloc");
        close(server_fd);
        unlink(socket_path);
        return EXIT_FAILURE;
    }

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;
    fds[0].revents = 0;
    nfds = 1;

    while (!stop_flag) {
        int ready = poll(fds, nfds, -1);
        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            exit_code = EXIT_FAILURE;
            break;
        }

        if (fds[0].revents & POLLIN) {
            while (1) {
                int client_fd = accept(server_fd, NULL, NULL);
                if (client_fd == -1) {
                    if (errno == EINTR) {
                        continue;
                    }
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    }
                    perror("accept");
                    break;
                }
                if (set_nonblocking(client_fd) == -1) {
                    perror("fcntl O_NONBLOCK client");
                    close(client_fd);
                    continue;
                }
                if (add_pollfd(&fds, &nfds, &cap, client_fd) == -1) {
                    perror("realloc");
                    close(client_fd);
                    continue;
                }
            }
        }

        for (i = 1; i < nfds; ) {
            short rev = fds[i].revents;
            if (rev == 0) {
                i++;
                continue;
            }

            if (rev & POLLNVAL) {
                remove_client(fds, &nfds, i);
                continue;
            }

            if (rev & (POLLIN | POLLHUP | POLLERR)) {
                ssize_t bytes_read = read(fds[i].fd, buf, sizeof(buf));
                if (bytes_read > 0) {
                    for (j = 0; j < bytes_read; ++j) {
                        buf[j] = (char)toupper((unsigned char)buf[j]);
                    }
                    if (write_all(STDOUT_FILENO, buf, (size_t)bytes_read) == -1) {
                        if (!stop_flag) {
                            perror("write");
                            exit_code = EXIT_FAILURE;
                        }
                        stop_flag = 1;
                        break;
                    }
                    i++;
                } else if (bytes_read == 0) {
                    remove_client(fds, &nfds, i);
                } else {
                    if (errno == EINTR) {
                        continue;
                    }
                    if ((errno == EAGAIN || errno == EWOULDBLOCK) && !(rev & (POLLHUP | POLLERR))) {
                        i++;
                    } else {
                        remove_client(fds, &nfds, i);
                    }
                }
            } else {
                i++;
            }
        }
    }

    for (i = 1; i < nfds; ++i) {
        close(fds[i].fd);
    }
    free(fds);
    close(server_fd);
    unlink(socket_path);

    return exit_code;
}
