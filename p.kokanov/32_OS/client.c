#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define PATH "sock"
#define BUFFER_SIZE 4096

int main() {
    char buf[BUFFER_SIZE];

    fgets(buf, sizeof(buf), stdin);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un addr = {AF_UNIX, PATH};
    connect(fd, (struct sockaddr *)&addr, sizeof(addr));

    write(fd, buf, strlen(buf));
    shutdown(fd, SHUT_WR);

    close(fd);
    return EXIT_SUCCESS;
}

