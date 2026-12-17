#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <errno.h>

int main(int argc, char *argv[])
{
    int sock = -1;
    struct sockaddr_un addr = {0};
    char text[512];

    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <socket> <text>\n", argv[0]);
        return 1;
    }

    if (strlen(argv[1]) >= sizeof(addr.sun_path) ||
        strlen(argv[2]) + 2 > sizeof(text))
    {
        fprintf(stderr, "Text or path too long\n");
        return 1;
    }

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, argv[1]);

    for (int i = 0; i < 100; ++i)
    {
        sock = socket(AF_UNIX, SOCK_STREAM, 0);
        if (sock == -1) { perror("socket"); return 1; }

        if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == 0)
            break;

        int error = errno;
        close(sock);
        sock = -1;

        if (error != ENOENT && error != ECONNREFUSED)
        {
            errno = error;
            perror("connect");
            return 1;
        }

        usleep(10000);
    }

    if (sock == -1)
    {
        fprintf(stderr, "Cannot connect to server\n");
        return 1;
    }

    size_t length = strlen(argv[2]);
    memcpy(text, argv[2], length);
    text[length++] = '\n';

    size_t sent = 0;

    while (sent < length)
    {
        ssize_t n = write(sock, text + sent, length - sent);

        if (n == -1 && errno == EINTR) continue;
        if (n <= 0)
        {
            perror("write");
            close(sock);
            return 1;
        }

        sent += n;
    }

    close(sock);
    return 0;
}

