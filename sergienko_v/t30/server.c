#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>

#define PATH "task30.sock"

int main(void)
{
    int server, client;
    struct sockaddr_un addr = {0};
    char buf[256];
    ssize_t n;

    server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server == -1) { perror("socket"); return 1; }

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, PATH);
    unlink(PATH);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("bind");
        close(server);
        return 1;
    }

    if (listen(server, 1) == -1)
    {
        perror("listen");
        close(server);
        unlink(PATH);
        return 1;
    }

    client = accept(server, NULL, NULL);
    if (client == -1)
    {
        perror("accept");
        close(server);
        unlink(PATH);
        return 1;
    }

    while ((n = read(client, buf, sizeof(buf))) != 0)
    {
        if (n == -1)
        {
            if (errno == EINTR) continue;
            perror("read");
            break;
        }

        for (ssize_t i = 0; i < n; ++i)
            putchar(toupper((unsigned char)buf[i]));

        fflush(stdout);
    }

    printf("\n");

    close(client);
    close(server);
    unlink(PATH);

    return n == -1 ? 1 : 0;
}
