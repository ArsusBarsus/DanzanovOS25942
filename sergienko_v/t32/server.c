#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/time.h>
#include <sys/file.h>
#include <fcntl.h>
#include <signal.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>

#define PATH "task32.sock"
#define MAX_CLIENTS 10
#define MAX_RESULTS 1000

static volatile sig_atomic_t stop = 0;

struct ClientInfo {
    int id;
    struct timeval start;
    long bytes;
};

struct Result {
    int id, complete;
    double ms;
    long bytes;
};

static struct ClientInfo info[MAX_CLIENTS];
static struct Result results[MAX_RESULTS];
static int count = 0, total = 0;

void stop_server(int sig)
{
    if (sig == SIGTERM || sig == SIGINT) stop = 1;
}

void finish_client(int i, int complete)
{
    struct timeval end;
    gettimeofday(&end, NULL);

    if (count < MAX_RESULTS)
    {
        results[count].id = info[i].id;
        results[count].bytes = info[i].bytes;
        results[count].ms =
            (end.tv_sec - info[i].start.tv_sec) * 1000.0 +
            (end.tv_usec - info[i].start.tv_usec) / 1000.0;
        results[count].complete = complete;
        ++count;
    }
}

void show_results(void)
{
    printf("\nClient times (SIGIO):\n");

    for (int i = 0; i < count; ++i)
        printf("Client %d: %.3f ms, %ld bytes%s\n",
               results[i].id, results[i].ms, results[i].bytes,
               results[i].complete ? "" : " (interrupted)");

    printf("Total clients: %d\n", total);
    fflush(stdout);
}

int set_async(int fd)
{
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1) return -1;

    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        if (errno == EPIPE) return 0;
        return -1;
    }

    if (fcntl(fd, F_SETOWN, getpid()) == -1)
    {
        if (errno == EPIPE) return 0;
        return -1;
    }

    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK | FASYNC) == -1)
    {
        if (errno == EPIPE) return 0;
        return -1;
    }

    return 0;
}

int main(void)
{
    int server, client, clients[MAX_CLIENTS], result = 0;
    struct sockaddr_un addr = {0};
    struct sigaction sa = {0};
    sigset_t blocked, wait_mask;
    char buf[8];
    ssize_t n;

    for (int i = 0; i < MAX_CLIENTS; ++i)
        clients[i] = -1;

    sa.sa_handler = stop_server;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGIO, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    sigemptyset(&blocked);
    sigaddset(&blocked, SIGIO);
    sigaddset(&blocked, SIGTERM);
    sigaddset(&blocked, SIGINT);

    if (sigprocmask(SIG_BLOCK, &blocked, &wait_mask) == -1)
    {
        perror("sigprocmask");
        return 1;
    }

    sigdelset(&wait_mask, SIGIO);
    sigdelset(&wait_mask, SIGTERM);
    sigdelset(&wait_mask, SIGINT);

    server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server == -1) { perror("socket"); return 1; }

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, PATH);
    unlink(PATH);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) == -1 ||
        listen(server, MAX_CLIENTS) == -1 ||
        set_async(server) == -1)
    {
        perror("server setup");
        close(server);
        unlink(PATH);
        return 1;
    }

    while (!stop)
    {
        while (1)
        {
            client = accept(server, NULL, NULL);

            if (client == -1)
            {
                if (errno == EINTR) continue;

                if (errno != EAGAIN && errno != EWOULDBLOCK)
                {
                    perror("accept");
                    result = 1;
                    stop = 1;
                }
                break;
            }

            int i;
            for (i = 0; i < MAX_CLIENTS; ++i)
                if (clients[i] == -1) break;

            if (i == MAX_CLIENTS)
            {
                close(client);
                continue;
            }

            if (set_async(client) == -1)
            {
                perror("set_async");
                close(client);
                result = 1;
                continue;
            }

            clients[i] = client;

            info[i].id = ++total;
            info[i].bytes = 0;
            gettimeofday(&info[i].start, NULL);
        }

        for (int i = 0; i < MAX_CLIENTS; ++i)
        {
            if (clients[i] == -1) continue;

            while (1)
            {
                n = read(clients[i], buf, sizeof(buf));

                if (n > 0)
                {
                    info[i].bytes += n;

                    for (ssize_t j = 0; j < n; ++j)
                        putchar(toupper((unsigned char)buf[j]));

                    fflush(stdout);
                }
                else if (n == -1 && errno == EINTR)
                    continue;
                else if (n == -1 &&
                         (errno == EAGAIN || errno == EWOULDBLOCK))
                    break;
                else
                {
                    if (n == -1)
                    {
                        perror("read");
                        result = 1;
                    }

                    finish_client(i, n == 0);
                    close(clients[i]);
                    clients[i] = -1;
                    break;
                }
            }
        }

        if (!stop) sigsuspend(&wait_mask);
    }

    for (int i = 0; i < MAX_CLIENTS; ++i)
    {
        if (clients[i] != -1)
        {
            finish_client(i, 0);
            close(clients[i]);
        }
    }

    close(server);
    unlink(PATH);
    show_results();

    return result;
}

