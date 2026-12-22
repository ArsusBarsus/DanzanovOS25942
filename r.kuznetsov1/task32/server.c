#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <aio.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define path "./socket32"
#define max_clients 64

static struct aiocb cbs[max_clients];
static char bufs[max_clients][BUFSIZ];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int active;

static void fail(const char *name)
{
    perror(name);
    exit(1);
}

static void write_all(int fd, const char *data, size_t size)
{
    while (size > 0) {
        ssize_t n = write(fd, data, size);
        if (n == -1)
            fail("write");
        data += n;
        size -= n;
    }
}

static void handler(int sig, siginfo_t *info, void *context)
{
    (void)sig;
    (void)info;
    (void)context;
}

static void add_client(int client)
{
    int i;

    pthread_mutex_lock(&lock);

    for (i = 0; i < max_clients && cbs[i].aio_fildes != -1; i++)
        ;

    if (i == max_clients) {
        fprintf(stderr, "слишком много клиентов\n");
        if (close(client) == -1)
            fail("close");
    } else {
        memset(&cbs[i], 0, sizeof(cbs[i]));
        cbs[i].aio_fildes = client;
        cbs[i].aio_buf = bufs[i];
        cbs[i].aio_nbytes = BUFSIZ;
        cbs[i].aio_sigevent.sigev_notify = SIGEV_SIGNAL;
        cbs[i].aio_sigevent.sigev_signo = SIGRTMIN;
        cbs[i].aio_sigevent.sigev_value.sival_int = i;
        active++;
        if (aio_read(&cbs[i]) == -1)
            fail("aio_read");
    }

    pthread_mutex_unlock(&lock);
}

static void *accept_clients(void *arg)
{
    int fd = *(int *)arg;
    int client;

    for (;;) {
        client = accept(fd, NULL, NULL);
        if (client == -1) {
            if (errno == EINTR)
                continue;
            fail("accept");
        }
        add_client(client);
    }
    return NULL;
}

static int finish_read(int slot)
{
    struct aiocb *cb = &cbs[slot];
    int error, i, left;
    ssize_t n;

    error = aio_error(cb);
    if (error == EINPROGRESS)
        return 1;
    n = aio_return(cb);

    if (n > 0) {
        for (i = 0; i < n; i++)
            bufs[slot][i] = toupper((unsigned char)bufs[slot][i]);
        write_all(STDOUT_FILENO, bufs[slot], n);
        if (aio_read(cb) == -1)
            fail("aio_read");
        return 1;
    }

    if (n == -1) {
        errno = error;
        perror("read");
    }

    pthread_mutex_lock(&lock);
    if (close(cb->aio_fildes) == -1)
        fail("close");
    cb->aio_fildes = -1;
    left = --active;
    pthread_mutex_unlock(&lock);

    return left > 0;
}

int main(void)
{
    struct sockaddr_un addr;
    struct sigaction sa;
    sigset_t set;
    siginfo_t info;
    pthread_t thread;
    int fd, i, error;

    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO;
    if (sigemptyset(&sa.sa_mask) == -1 ||
        sigaction(SIGRTMIN, &sa, NULL) == -1)
        fail("sigaction");
    if (sigemptyset(&set) == -1 || sigaddset(&set, SIGRTMIN) == -1)
        fail("sigaddset");
    if (sigprocmask(SIG_BLOCK, &set, NULL) == -1)
        fail("sigprocmask");

    for (i = 0; i < max_clients; i++)
        cbs[i].aio_fildes = -1;

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1)
        fail("socket");

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    if (unlink(path) == -1 && errno != ENOENT)
        fail("unlink");
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1)
        fail("bind");
    if (listen(fd, max_clients) == -1)
        fail("listen");

    error = pthread_create(&thread, NULL, accept_clients, &fd);
    if (error != 0) {
        errno = error;
        fail("pthread_create");
    }

    for (;;) {
        if (sigwaitinfo(&set, &info) == -1) {
            if (errno == EINTR)
                continue;
            fail("sigwaitinfo");
        }
        if (!finish_read(info.si_value.sival_int))
            break;
    }

    if (unlink(path) == -1)
        fail("unlink");
    return 0;
}
