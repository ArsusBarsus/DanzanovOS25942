#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCK_PATH "/tmp/socket.sock"
#define BUF_SIZE  256

int main(void) {
    int fd;
    struct sockaddr_un addr;
    char buf[BUF_SIZE];

    fd = socket(AF_UNIX, SOCK_STREAM, 0);

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        close(fd);
        exit(EXIT_FAILURE);
    }

    char *msg = "halo";
    write(fd, msg, strlen(msg));


    close(fd);
    return 0;
}
