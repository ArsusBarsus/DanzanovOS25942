#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>

static volatile sig_atomic_t stopping;

static void stop_handler(int sig) {
    (void)sig;
    stopping = 1;
}

static int write_all(int fd, const char *data, size_t size) {
    while (size > 0) {
        ssize_t n = write(fd, data, size);
        if (n == -1 && errno == EINTR && !stopping) {
            continue;
        }
        if (n <= 0) {
            return -1;
        }
        data += n;
        size -= (size_t)n;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "Использование: %s [путь_сокета]\n", argv[0]);
        return 1;
    }

    const char *path = argc == 2 ? argv[1] : "s31";
    struct sockaddr_un address = {0};
    address.sun_family = AF_UNIX;
    if (!path[0] || strlen(path) >= sizeof(address.sun_path)) {
        fputs("Недопустимая длина пути сокета\n", stderr);
        return 1;
    }

    strcpy(address.sun_path, path);

    int server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server == -1) {
        perror("socket");
        return 1;
    }

    if (bind(server, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server);
        return 1;
    }

    struct pollfd *fds = malloc(sizeof(*fds));
    if (!fds || listen(server, SOMAXCONN) == -1 || fcntl(server, F_SETFL, O_NONBLOCK) == -1) {
        perror("Подготовка сервера");
        free(fds);
        close(server);
        unlink(path);
        return 1;
    }

    fds[0].fd = server;
    fds[0].events = POLLIN;
    fds[0].revents = 0;

    size_t count = 1;

    struct sigaction sa = {0};
    sa.sa_handler = stop_handler;
    sigfillset(&sa.sa_mask);

    int signals[] = {SIGINT, SIGQUIT, SIGTERM, SIGHUP};

    int failed = 0;
    for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); ++i) {
        if (sigaction(signals[i], &sa, NULL) == -1) {
            failed = 1;
        }
    }

    signal(SIGPIPE, SIG_IGN);
    while (!stopping && !failed) {
        if (poll(fds, (nfds_t)count, 1000) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            failed = 1;
            break;
        }
        if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            failed = 1;
            break;
        }
        if (fds[0].revents & POLLIN) {
            int client = accept(server, NULL, NULL);
            if (client != -1) {
                struct pollfd *grown = realloc(fds, (count + 1) * sizeof(*fds));
                if (grown) {
                    fds = grown;
                }
                if (!grown || fcntl(client, F_SETFL, O_NONBLOCK) == -1) {
                    perror("Добавление клиента");
                    close(client);
                    failed = 1;
                    break;
                }
                fds[count].fd = client;
                fds[count].events = POLLIN;
                fds[count].revents = 0;
                ++count;
            } else if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK) {
                perror("accept");
                failed = 1;
                break;
            }
        }
        for (size_t i = 1; i < count && !stopping;) {
            if (!(fds[i].revents & (POLLIN | POLLHUP | POLLERR | POLLNVAL))) {
                ++i;
                continue;
            }
            char buffer[4096];
            ssize_t n = read(fds[i].fd, buffer, sizeof(buffer));
            if (n == -1 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) {
                ++i;
                continue;
            }
            if (n <= 0) {
                close(fds[i].fd);
                --count;
                fds[i] = fds[count];
                continue;
            }
            for (ssize_t j = 0; j < n; ++j) {
                buffer[j] = (char)toupper((unsigned char)buffer[j]);
            }
            if (write_all(STDOUT_FILENO, buffer, (size_t)n) == -1) {
                if (!stopping) {
                    perror("write");
                    failed = 1;
                }
                break;
            }
            ++i;
        }
    }

    for (size_t i = 0; i < count; ++i) {
        close(fds[i].fd);
    }

    free(fds);
    if (unlink(path) == -1) {
        perror("unlink");
        failed = 1;
    }

    return failed;
}
