#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#include <aio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define MAXCLIENTS 64
#define BUFSIZE 4096

struct client {
    int fd;
    unsigned long id;
    int active;
    int pending;
    struct aiocb cb;
    char rbuf[BUFSIZE];
    char lbuf[BUFSIZE];
    size_t llen;
};

static struct client cl[MAXCLIENTS];
static unsigned long next_id = 1;
static volatile sig_atomic_t stop_flag = 0;
static struct timespec t_start;
static struct timespec t_end;
static int timing_started = 0;
static int ls;

static void on_term(int sig) {
    (void)sig;
    stop_flag = 1;
}

static void emit(unsigned long id, char *s, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
    if (!timing_started) {
        clock_gettime(CLOCK_MONOTONIC, &t_start);
        timing_started = 1;
    }
    printf("[%lu] ", id);
    fwrite(s, 1, n, stdout);
    fflush(stdout);
    clock_gettime(CLOCK_MONOTONIC, &t_end);
}

static int post_read(struct client *c) {
    memset(&c->cb, 0, sizeof c->cb);
    c->cb.aio_fildes = c->fd;
    c->cb.aio_buf = c->rbuf;
    c->cb.aio_nbytes = BUFSIZE;
    c->cb.aio_sigevent.sigev_notify = SIGEV_NONE;
    if (aio_read(&c->cb) == -1) {
        return -1;
    }
    c->pending = 1;
    return 0;
}

static void close_client(struct client *c) {
    if (c->llen > 0) {
        emit(c->id, c->lbuf, c->llen);
    }
    close(c->fd);
    c->active = 0;
    c->pending = 0;
    c->llen = 0;
}

static void process_data(struct client *c, size_t n) {
    size_t off = 0;
    size_t space;
    size_t chunk;
    char *nl;
    size_t linelen;

    while (off < n) {
        if (c->llen == BUFSIZE) {
            emit(c->id, c->lbuf, c->llen);
            c->llen = 0;
        }
        space = BUFSIZE - c->llen;
        chunk = (n - off) < space ? (n - off) : space;
        memcpy(c->lbuf + c->llen, c->rbuf + off, chunk);
        c->llen += chunk;
        off += chunk;

        while ((nl = memchr(c->lbuf, '\n', c->llen)) != NULL) {
            linelen = (size_t)(nl - c->lbuf) + 1;
            emit(c->id, c->lbuf, linelen);
            memmove(c->lbuf, nl + 1, c->llen - linelen);
            c->llen -= linelen;
        }
    }
}

int main(int argc, char **argv) {
    int i;
    int slot;
    int cs;
    int nlist;
    int err;
    ssize_t n;
    struct sockaddr_un addr;
    struct sigaction sa;
    const struct aiocb *list[MAXCLIENTS];
    struct timespec timeout;

    if (argc != 2) {
        return 1;
    }

    ls = socket(AF_UNIX, SOCK_STREAM, 0);
    if (ls == -1) {
        return 1;
    }

    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, argv[1], sizeof addr.sun_path - 1);
    unlink(argv[1]);

    if (bind(ls, (struct sockaddr *)&addr, sizeof addr) == -1) {
        close(ls);
        return 1;
    }

    if (listen(ls, 16) == -1) {
        close(ls);
        unlink(argv[1]);
        return 1;
    }

    fcntl(ls, F_SETFL, O_NONBLOCK);

    for (i = 0; i < MAXCLIENTS; i++) {
        cl[i].active = 0;
    }

    sa.sa_handler = on_term;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    while (!stop_flag) {
        for (;;) {
            cs = accept(ls, NULL, NULL);
            if (cs == -1) {
                break;
            }
            slot = -1;
            for (i = 0; i < MAXCLIENTS; i++) {
                if (!cl[i].active) {
                    slot = i;
                    break;
                }
            }
            if (slot == -1) {
                close(cs);
            } else {
                fcntl(cs, F_SETFL, 0);
                cl[slot].active = 1;
                cl[slot].fd = cs;
                cl[slot].id = next_id++;
                cl[slot].llen = 0;
                cl[slot].pending = 0;
                if (post_read(&cl[slot]) == -1) {
                    close(cs);
                    cl[slot].active = 0;
                }
            }
        }

        nlist = 0;
        for (i = 0; i < MAXCLIENTS; i++) {
            if (cl[i].active && cl[i].pending) {
                list[nlist++] = &cl[i].cb;
            }
        }

        if (nlist > 0) {
            timeout.tv_sec = 0;
            timeout.tv_nsec = 100000000;
            aio_suspend((const struct aiocb * const *)list, nlist, &timeout);
        } else {
            usleep(10000);
        }

        for (i = 0; i < MAXCLIENTS; i++) {
            if (!cl[i].active || !cl[i].pending) {
                continue;
            }
            err = aio_error(&cl[i].cb);
            if (err == EINPROGRESS) {
                continue;
            }
            cl[i].pending = 0;
            if (err == 0) {
                n = aio_return(&cl[i].cb);
                if (n > 0) {
                    process_data(&cl[i], (size_t)n);
                    if (post_read(&cl[i]) == -1) {
                        close_client(&cl[i]);
                    }
                } else {
                    close_client(&cl[i]);
                }
            } else {
                close_client(&cl[i]);
            }
        }
    }

    if (timing_started) {
        double e = (double)(t_end.tv_sec - t_start.tv_sec)
                 + (double)(t_end.tv_nsec - t_start.tv_nsec) / 1e9;
        printf("elapsed: %.6f s\n", e);
        fflush(stdout);
    }

    for (i = 0; i < MAXCLIENTS; i++) {
        if (cl[i].active) {
            close(cl[i].fd);
        }
    }
    close(ls);
    unlink(argv[1]);

    return 0;
}