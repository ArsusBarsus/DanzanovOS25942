#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <poll.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define path "./socket31"
#define max_clients 64

static void write_all(int fd, const char *data, size_t size)
{
    while (size > 0) {
        ssize_t n = write(fd, data, size);
        if (n == -1) {
            perror("write");
            exit(1);
        }
        data += n;
        size -= n;
    }
}

int main(void)
{
    struct sockaddr_un addr;
    struct pollfd fds[max_clients + 1];
    char buf[BUFSIZ];
    int fd, client, i, j;
    int count = 1;
    int connected = 0;
    ssize_t n;

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        exit(1);
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    if (unlink(path) == -1 && errno != ENOENT) {
        perror("unlink");
        exit(1);
    }
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        exit(1);
    }
    if (listen(fd, max_clients) == -1) {
        perror("listen");
        exit(1);
    }

    fds[0].fd = fd;

    while (!connected || count > 1) {
        fds[0].events = count <= max_clients ? POLLIN : 0;

        if (poll(fds, count, -1) == -1) {
            perror("poll");
            exit(1);
        }

        for (i = count - 1; i > 0; i--) {
            if (!(fds[i].revents & (POLLIN | POLLHUP | POLLERR)))
                continue;

            n = read(fds[i].fd, buf, sizeof(buf));
            if (n > 0) {
                for (j = 0; j < n; j++)
                    buf[j] = toupper((unsigned char)buf[j]);
                write_all(STDOUT_FILENO, buf, n);
            } else {
                if (n == -1)
                    perror("read");
                if (close(fds[i].fd) == -1) {
                    perror("close");
                    exit(1);
                }
                fds[i] = fds[--count];
            }
        }

        if (fds[0].revents & POLLIN) {
            client = accept(fd, NULL, NULL);
            if (client == -1) {
                perror("accept");
                exit(1);
            }
            fds[count].fd = client;
            fds[count].events = POLLIN;
            count++;
            connected = 1;
        }
    }

    if (close(fd) == -1) {
        perror("close");
        exit(1);
    }
    if (unlink(path) == -1) {
        perror("unlink");
        exit(1);
    }
    return 0;
}
