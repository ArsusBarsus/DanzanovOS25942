#define _GNU_SOURCE
#include <ctype.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <unistd.h>

#define SOCK_PATH   "/tmp/socket.sock"
#define MAX_CLIENTS 100


static volatile sig_atomic_t io_flag = 0;

static void on_sigio(int sig) {
    (void) sig;
    io_flag = 1;
}


static void set_async(int fd) {
    fcntl(fd, F_SETOWN, getpid());
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_ASYNC | O_NONBLOCK);
}

/// ---------------------------------------------

void upscale(char *str) {
    if (str == NULL) {
        return;
    }
    for (size_t i = 0; str[i] != '\0'; i++) {
        str[i] = (char) toupper((unsigned char) str[i]);
    }
}

int main(void) {
    int server_fd; /// end point
    int client_fd; /// client socket

    struct sockaddr_un add; /// socket struct
    memset(&add, 0, sizeof(add));
    add.sun_family = AF_UNIX;


    char buffer[100];
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0); /// create socket


    unlink(SOCK_PATH); /// remove old socket file if exists

    strcpy(add.sun_path, SOCK_PATH);

    if (bind(server_fd, (struct sockaddr *) &add, sizeof(add)) == -1) {
        /// link socket to file
        perror("bind");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    signal(SIGIO, on_sigio);

    if (listen(server_fd, 5) == -1) {
        /// make status of socket with queue 5 clients
        perror("listen");
        close(server_fd);
        exit(EXIT_FAILURE);
    }


    struct pollfd fds[MAX_CLIENTS + 1];
    int nfds = 1;

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;


    set_async(server_fd);

    while (1) {
        if (!io_flag) {
            pause();
        }
        io_flag = 0;

        if (fds[0].revents & POLLIN) {
            client_fd = accept(server_fd, NULL, NULL); /// get client and create socket
            if (client_fd != -1) {
                if (nfds < MAX_CLIENTS + 1) {
                    fds[nfds].fd = client_fd;
                    fds[nfds].events = POLLIN;
                    nfds++;
                } else {
                    close(client_fd); /// limit
                }
            }
        }

        for (int i = 1; i < nfds; i++) {
            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                int size = read(fds[i].fd, buffer, sizeof(buffer) - 1); /// get msg

                if (size > 0) {
                    buffer[size] = '\0';
                    upscale(buffer);
                    printf("%s", buffer);
                } else {
                    close(fds[i].fd);
                    fds[i] = fds[nfds - 1];
                    nfds--;
                    i--;
                }
            }
        }
    }

    close(server_fd);
    unlink(SOCK_PATH);
    return 0;
}
