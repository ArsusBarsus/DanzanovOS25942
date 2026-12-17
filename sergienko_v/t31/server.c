#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <signal.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>

#define PATH "task31.sock"
#define MAX_CLIENTS 10

static volatile sig_atomic_t stop = 0;

void stop_server(int sig)
{
    (void)sig;
    stop = 1;
}

int main(void)
{
    int server, client, result = 0;
    struct sockaddr_un addr = {0};
    struct pollfd fds[MAX_CLIENTS + 1];
    struct sigaction sa = {0};
    char buf[256];
    ssize_t n;

    sa.sa_handler = stop_server;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server == -1) { perror("socket"); return 1; }

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, PATH);
    unlink(PATH);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) == -1 ||
        listen(server, MAX_CLIENTS) == -1)
    {
        perror("server setup");
        close(server);
        unlink(PATH);
        return 1;
    }

    for (int i = 0; i <= MAX_CLIENTS; ++i)
    {
        fds[i].fd = -1;
        fds[i].events = POLLIN;
        fds[i].revents = 0;
    }

    fds[0].fd = server;

    while (!stop)
    {
        int ready = poll(fds, MAX_CLIENTS + 1, -1);

        if (ready == -1)
        {
            if (errno == EINTR) continue;
            perror("poll");
            result = 1;
            break;
        }

        if (fds[0].revents & POLLIN)
        {
            client = accept(server, NULL, NULL);

            if (client == -1)
            {
                if (errno != EINTR) perror("accept");
            }
            else
            {
                int i;
                for (i = 1; i <= MAX_CLIENTS; ++i)
                    if (fds[i].fd == -1) break;

                if (i <= MAX_CLIENTS)
                {
                    fds[i].fd = client;
                    fds[i].revents = 0;
                }
                else close(client);
            }
        }

        for (int i = 1; i <= MAX_CLIENTS; ++i)
        {
            if (fds[i].fd == -1) continue;

            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR | POLLNVAL))
            {
                n = read(fds[i].fd, buf, sizeof(buf));

                if (n > 0)
                {
                    for (ssize_t j = 0; j < n; ++j)
                        putchar(toupper((unsigned char)buf[j]));

                    fflush(stdout);
                }
                else if (n == 0 || (n == -1 && errno != EINTR))
                {
                    if (n == -1) perror("read");
                    close(fds[i].fd);
                    fds[i].fd = -1;
                    fds[i].revents = 0;
                }
            }
        }
    }

    for (int i = 1; i <= MAX_CLIENTS; ++i)
        if (fds[i].fd != -1) close(fds[i].fd);

    close(server);
    unlink(PATH);
    return result;
}

