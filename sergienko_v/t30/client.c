#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <errno.h>

#define PATH "task30.sock"

int main(int argc, char *argv[])
{
    int sock;
    struct sockaddr_un addr = {0};

    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <text>\n", argv[0]);
        return 1;
    }

    sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock == -1) { perror("socket"); return 1; }

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, PATH);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("connect");
        close(sock);
        return 1;
    }

    const char *text = argv[1];
    size_t length = strlen(text);

    while (length > 0)
    {
        ssize_t n = write(sock, text, length);

        if (n == -1)
        {
            if (errno == EINTR) continue;
            perror("write");
            close(sock);
            return 1;
        }

        text += n;
        length -= n;
    }

    close(sock);
    return 0;
}
