#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <signal.h>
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
        fprintf(stderr, "Использование: %s [путь_сокета] < файл\n", argv[0]);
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

    if (connect(server, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        close(server);
        return 1;
    }

    signal(SIGPIPE, SIG_IGN);

    char buffer[4096];

    int failed = 0;
    for (;;) {
        ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (n == -1 && errno == EINTR) {
            continue;
        }
        if (n == 0) {
            break;
        }
        if (n == -1 || write_all(server, buffer, (size_t)n) == -1) {
            perror("Передача текста");
            failed = 1;
            break;
        }
    }

    if (close(server) == -1) {
        failed = 1;
    }

    return failed;
}
