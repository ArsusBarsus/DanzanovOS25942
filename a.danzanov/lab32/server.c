#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#if defined(__sun)
#include <stropts.h>
#include <sys/ioctl.h>
#endif

#define SOCKET_PATH "/tmp/uds_lab32.sock"
#define MAX_CLIENTS 64
#define BUF_SIZE 256

static volatile sig_atomic_t io_event = 0;

static void handle_io_signal(int sig) {
    (void)sig;
    io_event = 1;
}

static int enable_async_nonblock(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL");
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl F_SETFL O_NONBLOCK");
        return -1;
    }
    if (fcntl(fd, F_SETOWN, getpid()) == -1) {
        perror("fcntl F_SETOWN");
        return -1;
    }

#if defined(FASYNC)
    (void)fcntl(fd, F_SETFL, flags | O_NONBLOCK | FASYNC);
#elif defined(O_ASYNC)
    (void)fcntl(fd, F_SETFL, flags | O_NONBLOCK | O_ASYNC);
#endif

#if defined(I_SETSIG)
    if (ioctl(fd, I_SETSIG, S_RDNORM | S_INPUT) == -1) {
        if (errno != EINVAL && errno != EPIPE) {
            perror("ioctl I_SETSIG");
        }
    }
#endif
    return 0;
}

int main(int argc, char *argv[]) {
    const char *sock_path = (argc >= 2 && argv[1][0] != '\0') ? argv[1] : SOCKET_PATH;

    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    unlink(SOCKET_PATH);

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 16) == -1) {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_io_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

#ifdef SIGPOLL
    if (sigaction(SIGPOLL, &sa, NULL) == -1) {
        perror("sigaction SIGPOLL");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }
#endif
#ifdef SIGIO
    if (sigaction(SIGIO, &sa, NULL) == -1) {
        perror("sigaction SIGIO");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }
#endif

    if (enable_async_nonblock(server_fd) == -1) {
        perror("enable_async_nonblock server");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    int clients[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i] = -1;
    }

    char buf[BUF_SIZE];
    printf("Server (async signal I/O) listening on %s\n", SOCKET_PATH);
    fflush(stdout);

    while (1) {
        sigset_t block_mask, old_mask, wait_mask;
        sigemptyset(&block_mask);
#ifdef SIGPOLL
        sigaddset(&block_mask, SIGPOLL);
#endif
#ifdef SIGIO
        sigaddset(&block_mask, SIGIO);
#endif
        sigprocmask(SIG_BLOCK, &block_mask, &old_mask);

        while (!io_event) {
            wait_mask = old_mask;
            sigsuspend(&wait_mask);
        }
        io_event = 0;

        sigprocmask(SIG_SETMASK, &old_mask, NULL);

        // Принятие ожидающий соединений
        while (1) {
            int cfd = accept(server_fd, NULL, NULL);
            if (cfd == -1) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    break;
                }
                if (errno == EINTR) {
                    continue;
                }
                perror("accept");
                break;
            }

            if (enable_async_nonblock(cfd) == -1) {
                perror("enable_async_nonblock client");
                close(cfd);
                continue;
            }

            int placed = 0;
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (clients[i] == -1) {
                    clients[i] = cfd;
                    placed = 1;
                    break;
                }
            }
            if (!placed) {
                fprintf(stderr, "Too many clients, closing connection\n");
                close(cfd);
            }
        }

        // Чтение данныз
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int cfd = clients[i];
            if (cfd == -1) {
                continue;
            }

            while (1) {
                ssize_t n = read(cfd, buf, sizeof(buf));
                if (n > 0) {
                    for (ssize_t k = 0; k < n; k++) {
                        buf[k] = (char)toupper((unsigned char)buf[k]);
                    }
                    if (write(STDOUT_FILENO, buf, (size_t)n) == -1) {
                        perror("write stdout");
                    }
                } else if (n == 0) {
                    close(cfd);
                    clients[i] = -1;
                    break;
                } else {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    }
                    if (errno == EINTR) {
                        continue;
                    }
                    perror("read client");
                    close(cfd);
                    clients[i] = -1;
                    break;
                }
            }
        }
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] != -1) {
            close(clients[i]);
        }
    }
    close(server_fd);
    unlink(SOCKET_PATH);
    return 0;
}
