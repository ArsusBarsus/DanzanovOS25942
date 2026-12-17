#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

static int write_all(int fd, const char *data, size_t size) {
    while (size > 0) {
        ssize_t n = write(fd, data, size);
        if (n == -1 && errno == EINTR) {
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

    const char *path = argc == 2 ? argv[1] : "s30";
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

    int client = -1, failed = 0;
    if (listen(server, 1) != -1) {
        do {
            client = accept(server, NULL, NULL);
        } while (client == -1 && errno == EINTR);
    }

    if (client == -1) {
        perror("Ожидание клиента");
        failed = 1;
    }

    char buffer[4096];
    while (client != -1) {
        ssize_t n = read(client, buffer, sizeof(buffer));
        if (n == -1 && errno == EINTR) {
            continue;
        }
        if (n == 0) {
            break;
        }
        if (n == -1) {
            perror("read");
            failed = 1;
            break;
        }
        for (ssize_t i = 0; i < n; ++i) {
            buffer[i] = (char)toupper((unsigned char)buffer[i]);
        }
        if (write_all(STDOUT_FILENO, buffer, (size_t)n) == -1) {
            perror("write");
            failed = 1;
            break;
        }
    }

    if (client != -1) {
        close(client);
    }

    close(server);
    if (unlink(path) == -1) {
        perror("unlink");
        failed = 1;
    }

    return failed;
}
