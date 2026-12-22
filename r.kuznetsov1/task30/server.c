#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define path "./socket30"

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
    char buf[BUFSIZ];
    int fd, client;
    ssize_t n, i;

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

    if (listen(fd, 1) == -1) {
        perror("listen");
        exit(1);
    }

    client = accept(fd, NULL, NULL);
    if (client == -1) {
        perror("accept");
        exit(1);
    }

    while ((n = read(client, buf, sizeof(buf))) > 0) {
        for (i = 0; i < n; i++)
            buf[i] = toupper((unsigned char)buf[i]);
        write_all(STDOUT_FILENO, buf, n);
    }
    if (n == -1) {
        perror("read");
        exit(1);
    }

    if (close(client) == -1) {
        perror("close");
        exit(1);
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
