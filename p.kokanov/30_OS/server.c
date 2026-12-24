#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define PATH "sock"
#define BUFFER_SIZE 4096

int main() {
    unlink(PATH);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un addr = {AF_UNIX, PATH};

    bind(fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(fd, 1);

    int client = accept(fd, NULL, NULL);

    char buf[BUFFER_SIZE];
    ssize_t bytes;
    size_t total = 0;

    while ((bytes = read(client, buf + total, sizeof(buf) - 1 - total)) > 0) {
        total += bytes;
    }

    buf[total] = '\0';

    for (char *ptr = buf; *ptr != '\0'; ++ptr) {
        *ptr = toupper((unsigned char)*ptr);
    }

    write(client, buf, total);

    close(client);
    close(fd);
    unlink(PATH);

    return EXIT_SUCCESS;
}

