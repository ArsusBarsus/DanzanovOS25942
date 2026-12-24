#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#ifdef __sun
#include <sys/filio.h>
#include <sys/sockio.h>
#endif

#define DEFAULT_SOCKET_PATH "/tmp/t32_terenteva.sock"
#define BUF_SIZE 4096
#define INITIAL_CAP 16

static volatile sig_atomic_t stop_flag = 0;
static volatile sig_atomic_t sigio_flag = 0;

static void handle_stop(int sig) {
    (void)sig;
    stop_flag = 1;
}

static void handle_sigio(int sig) {
    (void)sig;
    sigio_flag = 1;
}

static const char *get_socket_path(void) {
    const char *env = getenv("TASK32_SOCKET");
    return (env != NULL && env[0] != '\0') ? env : DEFAULT_SOCKET_PATH;
}

static int enable_async_io(int fd) {
    int flags;
    int on = 1;
    pid_t pid = getpid();

    flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        return -1;
    }

    if (fcntl(fd, F_SETOWN, pid) == -1) {
#ifdef SIOCSPGRP
        if (ioctl(fd, SIOCSPGRP, &pid) == -1) {
            return -1;
        }
#else
        return -1;
#endif
    }

    if (ioctl(fd, FIOASYNC, &on) == -1) {
#ifdef O_ASYNC
        flags = fcntl(fd, F_GETFL, 0);
        if (flags == -1 || fcntl(fd, F_SETFL, flags | O_ASYNC) == -1) {
            return -1;
        }
#else
        return -1;
#endif
    }

    return 0;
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

static int add_client(int **clients, size_t *nclients, size_t *cap, int fd) {
    if (*nclients >= *cap) {
        size_t new_cap = (*cap) * 2;
        int *tmp = (int *)realloc(*clients, new_cap * sizeof(int));
        if (tmp == NULL) {
            return -1;
        }
        *clients = tmp;
        *cap = new_cap;
    }
    (*clients)[*nclients] = fd;
    (*nclients)++;
    return 0;
}

static void remove_client(int *clients, size_t *nclients, size_t index) {
    close(clients[index]);
    clients[index] = clients[*nclients - 1];
    (*nclients)--;
}

int main(void) {
    const char *socket_path = get_socket_path();
    int server_fd = -1;
    struct sockaddr_un addr;
    struct sigaction sa_stop;
    struct sigaction sa_io;
    sigset_t block_mask;
    sigset_t wait_mask;
    int *clients = NULL;
    size_t nclients = 0;
    size_t cap = INITIAL_CAP;
    char buf[BUF_SIZE];
    size_t i;
    ssize_t j;
    int exit_code = EXIT_SUCCESS;

    memset(&sa_stop, 0, sizeof(sa_stop));
    sa_stop.sa_handler = handle_stop;
    sigemptyset(&sa_stop.sa_mask);
    sigaction(SIGINT, &sa_stop, NULL);
    sigaction(SIGTERM, &sa_stop, NULL);

    memset(&sa_io, 0, sizeof(sa_io));
    sa_io.sa_handler = handle_sigio;
    sigemptyset(&sa_io.sa_mask);
    sigaction(SIGIO, &sa_io, NULL);

    signal(SIGPIPE, SIG_IGN);

    sigemptyset(&block_mask);
    sigaddset(&block_mask, SIGIO);
    sigaddset(&block_mask, SIGINT);
    sigaddset(&block_mask, SIGTERM);
    if (sigprocmask(SIG_BLOCK, &block_mask, &wait_mask) == -1) {
        perror("sigprocmask");
        return EXIT_FAILURE;
    }
    sigdelset(&wait_mask, SIGIO);
    sigdelset(&wait_mask, SIGINT);
    sigdelset(&wait_mask, SIGTERM);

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

    if (enable_async_io(server_fd) == -1) {
        perror("enable_async_io");
        close(server_fd);
        unlink(socket_path);
        return EXIT_FAILURE;
    }

    clients = (int *)malloc(cap * sizeof(int));
    if (clients == NULL) {
        perror("malloc");
        close(server_fd);
        unlink(socket_path);
        return EXIT_FAILURE;
    }

    while (!stop_flag) {
        int activity;

        do {
            activity = 0;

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
                if (enable_async_io(client_fd) == -1) {
                    perror("enable_async_io client");
                    close(client_fd);
                    continue;
                }
                if (add_client(&clients, &nclients, &cap, client_fd) == -1) {
                    perror("realloc");
                    close(client_fd);
                    continue;
                }
                activity = 1;
            }

            for (i = 0; i < nclients; ) {
                ssize_t bytes_read = read(clients[i], buf, sizeof(buf));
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
                    activity = 1;
                    i++;
                } else if (bytes_read == 0) {
                    remove_client(clients, &nclients, i);
                    activity = 1;
                } else {
                    if (errno == EINTR) {
                        continue;
                    }
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        i++;
                    } else {
                        remove_client(clients, &nclients, i);
                        activity = 1;
                    }
                }
            }
        } while (activity && !stop_flag);

        if (!stop_flag) {
            sigio_flag = 0;
            sigsuspend(&wait_mask);
        }
    }

    for (i = 0; i < nclients; ++i) {
        close(clients[i]);
    }
    free(clients);
    close(server_fd);
    unlink(socket_path);

    return exit_code;
}
