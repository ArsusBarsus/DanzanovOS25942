#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stropts.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define SOCK_PATH   "/tmp/socket.sock"
#define MAX_CLIENTS 100

static volatile sig_atomic_t io_flag = 0;

static void on_sigpoll(int sig) {
    (void)sig;
    io_flag = 1;
}

static void set_async(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);

    if (ioctl(fd, I_SETSIG, S_RDNORM) == -1) {
        perror("ioctl I_SETSIG");
    }
}

void upscale(char *str) {
    if (str == NULL) {
        return;
    }
    for (size_t i = 0; str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

int main(void) {
    int server_fd;
    int client_fd;
    int clients[MAX_CLIENTS];
    int nclients = 0;

    struct sockaddr_un add;
    memset(&add, 0, sizeof(add));
    add.sun_family = AF_UNIX;

    char buffer[100];

    sigset(SIGPOLL, on_sigpoll);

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

    set_async(server_fd);

    while (1) {
        if (!io_flag) {
            pause();
        }
        io_flag = 0;

        while ((client_fd = accept(server_fd, NULL, NULL)) != -1) {
            if (nclients < MAX_CLIENTS) {
                set_async(client_fd);
                clients[nclients++] = client_fd;
            } else {
                close(client_fd);
            }
        }

        for (int i = 0; i < nclients; i++) {
            int size;
            while ((size = read(clients[i], buffer, sizeof(buffer) - 1)) > 0) {
                buffer[size] = '\0';
                upscale(buffer);
                printf("%s", buffer);
                fflush(stdout);
            }

            if (size == 0 || (size == -1 && errno != EAGAIN && errno != EWOULDBLOCK)) {
                close(clients[i]);
                clients[i] = clients[nclients - 1];
                nclients--;
                i--;
            }
        }
    }

    close(server_fd);
    unlink(SOCK_PATH);
    return 0;
}
