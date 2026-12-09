#include <aio.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define SOCK_PATH   "/tmp/socket.sock"
#define MAX_CLIENTS 100
#define BUF_SIZE    100

typedef struct {
    int active;
    struct aiocb cb;
    char buf[BUF_SIZE];
} client_aio_t;

static client_aio_t clients[MAX_CLIENTS];
static volatile sig_atomic_t aio_done = 0;

void upscale(char *str) {
    if (str == NULL) {
        return;
    }
    for (size_t i = 0; str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

static void on_aio_sig(int sig) {
    (void)sig;
    aio_done = 1;
}

static int start_aio_read(int idx) {
    memset(&clients[idx].cb, 0, sizeof(struct aiocb));
    clients[idx].cb.aio_fildes = clients[idx].cb.aio_fildes;
    return 0;
}

static int queue_read(int idx, int fd) {
    memset(&clients[idx].cb, 0, sizeof(struct aiocb));
    clients[idx].cb.aio_fildes = fd;
    clients[idx].cb.aio_buf = clients[idx].buf;
    clients[idx].cb.aio_nbytes = BUF_SIZE - 1;
    clients[idx].cb.aio_sigevent.sigev_notify = SIGEV_SIGNAL;
    clients[idx].cb.aio_sigevent.sigev_signo = SIGUSR1;

    if (aio_read(&clients[idx].cb) == -1) {
        perror("aio_read");
        return -1;
    }
    return 0;
}

int main(void) {
    int server_fd;
    int client_fd;

    struct sockaddr_un add;
    memset(&add, 0, sizeof(add));
    add.sun_family = AF_UNIX;

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_aio_sig;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    unlink(SOCK_PATH);
    strcpy(add.sun_path, SOCK_PATH);

    if (bind(server_fd, (struct sockaddr *)&add, sizeof(add)) == -1) {
        perror("bind");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 5) == -1) {
        perror("listen");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    while (1) {
        if (aio_done) {
            aio_done = 0;
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (!clients[i].active) {
                    continue;
                }
                int err = aio_error(&clients[i].cb);
                if (err == EINPROGRESS) {
                    continue;
                }

                ssize_t size = aio_return(&clients[i].cb);
                int fd = clients[i].cb.aio_fildes;

                if (size > 0) {
                    clients[i].buf[size] = '\0';
                    upscale(clients[i].buf);
                    printf("%s", clients[i].buf);
                    fflush(stdout);

                    if (queue_read(i, fd) == -1) {
                        close(fd);
                        clients[i].active = 0;
                    }
                } else {
                    close(fd);
                    clients[i].active = 0;
                }
            }
        }

        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            break;
        }

        int slot = -1;
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (!clients[i].active) {
                slot = i;
                break;
            }
        }

        if (slot != -1) {
            clients[slot].active = 1;
            if (queue_read(slot, client_fd) == -1) {
                close(client_fd);
                clients[slot].active = 0;
            }
        } else {
            close(client_fd);
        }
    }

    close(server_fd);
    unlink(SOCK_PATH);
    return 0;
}
