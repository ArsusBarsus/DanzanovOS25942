#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <errno.h>

int send_all(int fd, const char *text)
{
    size_t len = strlen(text);
    size_t sent = 0;

    while (sent < len)
    {
        ssize_t n = write(fd, text + sent, len - sent);

        if (n == -1 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s <socket> <message1> [message2] ...\n",
                argv[0]);
        return 1;
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1)
    {
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;

    if (strlen(argv[1]) >= sizeof(addr.sun_path))
    {
        fprintf(stderr, "Socket path too long\n");
        close(fd);
        return 1;
    }

    strcpy(addr.sun_path, argv[1]);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("connect");
        close(fd);
        return 1;
    }

    for (int i = 2; i < argc; ++i)
    {
        if (send_all(fd, argv[i]) == -1 ||
            send_all(fd, "\n") == -1)
        {
            perror("write");
            close(fd);
            return 1;
        }
    }

    close(fd);
    return 0;
}
