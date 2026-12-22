#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <poll.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/uds_lab31.sock"
#define MAX_CLIENTS 64
#define BUF_SIZE 256

int main(void) {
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

    struct pollfd fds[MAX_CLIENTS + 1];
    for (int i = 0; i <= MAX_CLIENTS; i++) {
        fds[i].fd = -1;
        fds[i].events = 0;
        fds[i].revents = 0;
    }

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;

    int active_clients = 0;
    char buf[BUF_SIZE];

    printf("Server (poll) listening on %s\n", SOCKET_PATH);
    fflush(stdout);

    while (1) {
        int ready = poll(fds, (nfds_t)(MAX_CLIENTS + 1), -1);
        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            break;
        }

        // Новое входящее подключение
        if (fds[0].revents & POLLIN) {
            int client_fd = accept(server_fd, NULL, NULL);
            if (client_fd == -1) {
                if (errno != EINTR) {
                    perror("accept");
                }
            } else {
                int placed = 0;
                for (int i = 1; i <= MAX_CLIENTS; i++) {
                    if (fds[i].fd == -1) {
                        fds[i].fd = client_fd;
                        fds[i].events = POLLIN;
                        active_clients++;
                        placed = 1;
                        break;
                    }
                }
                if (!placed) {
                    fprintf(stderr, "Too many clients, closing connection\n");
                    close(client_fd);
                }
            }
        }

        // Данные или отключение от существующих клиентов
        for (int i = 1; i <= MAX_CLIENTS; i++) {
            int cfd = fds[i].fd;
            if (cfd == -1) {
                continue;
            }

            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                ssize_t n = read(cfd, buf, sizeof(buf));
                if (n > 0) {
                    for (ssize_t k = 0; k < n; k++) {
                        buf[k] = (char)toupper((unsigned char)buf[k]);
                    }
                    if (write(STDOUT_FILENO, buf, (size_t)n) == -1) {
                        perror("write stdout");
                    }
                } else {
                    if (n == -1 && errno != ECONNRESET) {
                        perror("read client");
                    }
                    close(cfd);
                    fds[i].fd = -1;
                    fds[i].events = 0;
                    active_clients--;
                }
            }
        }
    }

    for (int i = 0; i <= MAX_CLIENTS; i++) {
        if (fds[i].fd != -1) {
            close(fds[i].fd);
        }
    }
    unlink(SOCKET_PATH);
    return 0;
}
