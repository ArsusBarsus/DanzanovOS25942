#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <aio.h>
#include <errno.h>
#include <signal.h>

#define MAX_CLIENTS 32
#define BUFSZ 128

struct client {
    int fd;
    struct aiocb rq;
    char buf[BUFSZ];
};

static struct client clients[MAX_CLIENTS];

static void on_sigio(int sig, siginfo_t *info, void *context) {
    int saved_errno = errno;
    ssize_t n;
    int e;

    (void)sig;
    (void)info;
    (void)context;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        struct client *c = &clients[i];

        if (c->fd == -1)
            continue;

        e = aio_error(&c->rq);
        if (e == EINPROGRESS)
            continue;

        n = aio_return(&c->rq);

        if (e == EINTR) {
            if (aio_read(&c->rq) != 0) {
                close(c->fd);
                c->fd = -1;
            }
            continue;
        }

        if (e != 0) {
            close(c->fd);
            c->fd = -1;
            continue;
        }

        if (n > 0) {
            ssize_t off = 0;

            for (ssize_t j = 0; j < n; j++)
                c->buf[j] = toupper((unsigned char)c->buf[j]);

            while (off < n) {
                ssize_t w = write(STDOUT_FILENO, c->buf + off, n - off);

                if (w == -1) {
                    if (errno == EINTR)
                        continue;
                    break;
                }
                if (w == 0)
                    break;
                off += w;
            }

            if (aio_read(&c->rq) != 0) {
                close(c->fd);
                c->fd = -1;
            }
        } else if (n == 0) {
            close(c->fd);
            c->fd = -1;
        } else {
            close(c->fd);
            c->fd = -1;
        }
    }

    errno = saved_errno;
}

int main(){
    struct client *c;
    struct sigaction sa;
    sigset_t block;
    sigset_t oldmask;
    int fd;
    int i;

    for (i = 0; i < MAX_CLIENTS; i++)
        clients[i].fd = -1;

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fd == -1){
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "socket");

    unlink("socket");

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("bind");
        return 1;
    }

    if (listen(fd, 16) == -1) {
        perror("listen");
        return 1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_sigio;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGIO, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    sigemptyset(&block);
    sigaddset(&block, SIGIO);

    while (1){
        int client = accept(fd, NULL, NULL);

        if (client == -1){
            if (errno == EINTR)
                continue;
            perror("accept");
            return 1;
        }

        if (sigprocmask(SIG_BLOCK, &block, &oldmask) == -1) {
            perror("sigprocmask");
            return 1;
        }

        int placed = 0;
        for (i = 0; i < MAX_CLIENTS; i++){
            c = &clients[i];
            if (c->fd != -1)
                continue;

            c->fd = client;
            memset(&c->rq, 0, sizeof(c->rq));
            c->rq.aio_fildes = client;
            c->rq.aio_buf = c->buf;
            c->rq.aio_nbytes = sizeof(c->buf);
            c->rq.aio_sigevent.sigev_notify = SIGEV_SIGNAL;
            c->rq.aio_sigevent.sigev_signo = SIGIO;
            c->rq.aio_sigevent.sigev_value.sival_ptr = c;
            if (aio_read(&c->rq) != 0) {
                perror("aio_read");
                close(client);
                c->fd = -1;
            }
            placed = 1;
            break;
        }

        if (!placed) {
            fprintf(stderr, "too many clients\n");
            close(client);
        }

        sigprocmask(SIG_SETMASK, &oldmask, NULL);
    }

    return 0;
}

