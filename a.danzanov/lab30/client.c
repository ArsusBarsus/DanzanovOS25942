#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/uds_lab30.sock"

int main(int argc, char *argv[]) {
    int sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        close(sock_fd);
        return 1;
    }

    const char *text = (argc > 1) ? argv[1] : "Hello, Unix Domain Socket! Mixed Case 123.\n";
    size_t len = strlen(text);

    if (write(sock_fd, text, len) == -1) {
        perror("write");
        close(sock_fd);
        return 1;
    }

    /* Если строка передана аргументом без '\n', добавим перевод строки для красоты вывода */
    if (argc > 1) {
        write(sock_fd, "\n", 1);
    }

    /* Закрываем сокет (разрыв соединения), после чего оба процесса завершатся */
    close(sock_fd);
    return 0;
}
