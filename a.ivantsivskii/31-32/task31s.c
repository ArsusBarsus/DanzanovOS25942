#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <poll.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define MAXCLIENTS 64

struct client {
    unsigned long id;
    size_t len;
    char buf[4096];
};

static volatile sig_atomic_t stop_flag = 0;
static struct timespec t_start;
static struct timespec t_end;
static int timing_started = 0;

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

int main(int argc, char **argv) {
    int ls;
    int cs;
    struct sockaddr_un addr;
    static struct pollfd pf[MAXCLIENTS + 1];
    static struct client cl[MAXCLIENTS + 1];
    size_t nfds = 1;
    size_t i;
    size_t len;
    unsigned long next_id = 1;
    char *nl;
    ssize_t n;
    struct sigaction sa;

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

    pf[0].fd = ls;
    pf[0].events = POLLIN;

    sa.sa_handler = on_term;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    while (!stop_flag) {
        if (poll(pf, (nfds_t)nfds, -1) == -1) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        if (pf[0].revents & POLLIN) {
            cs = accept(ls, NULL, NULL);
            if (cs != -1) {
                if (nfds <= MAXCLIENTS) {
                    pf[nfds].fd = cs;
                    pf[nfds].events = POLLIN;
                    pf[nfds].revents = 0;
                    cl[nfds].id = next_id++;
                    cl[nfds].len = 0;
                    nfds++;
                } else {
                    close(cs);
                }
            }
        }

        i = 1;
        while (i < nfds) {
            if ((pf[i].revents & (POLLIN | POLLHUP | POLLERR)) == 0) {
                i++;
                continue;
            }

            n = read(pf[i].fd, cl[i].buf + cl[i].len, sizeof cl[i].buf - cl[i].len);

            if (n > 0) {
                cl[i].len += (size_t)n;

                while ((nl = memchr(cl[i].buf, '\n', cl[i].len)) != NULL) {
                    len = (size_t)(nl - cl[i].buf) + 1;
                    emit(cl[i].id, cl[i].buf, len);
                    memmove(cl[i].buf, nl + 1, cl[i].len - len);
                    cl[i].len -= len;
                }

                if (cl[i].len == sizeof cl[i].buf) {
                    emit(cl[i].id, cl[i].buf, cl[i].len);
                    cl[i].len = 0;
                }

                i++;
                continue;
            }

            if (cl[i].len > 0) {
                emit(cl[i].id, cl[i].buf, cl[i].len);
            }

            close(pf[i].fd);
            pf[i] = pf[nfds - 1];
            cl[i] = cl[nfds - 1];
            nfds--;
        }
    }

    if (timing_started) {
        double e = (double)(t_end.tv_sec - t_start.tv_sec)
                 + (double)(t_end.tv_nsec - t_start.tv_nsec) / 1e9;
        printf("elapsed: %.6f s\n", e);
        fflush(stdout);
    }

    for (i = 1; i < nfds; i++) {
        close(pf[i].fd);
    }
    close(ls);
    unlink(argv[1]);

    return 0;
}