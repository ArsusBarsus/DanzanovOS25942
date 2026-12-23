#define _GNU_SOURCE
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <aio.h>

#define MAX 12
#define BLOCK 16384

struct aiocb requests[MAX];
const struct aiocb *pending[MAX];
unsigned char buf[MAX][BLOCK];

const char *path;
volatile sig_atomic_t stop = 0;

void cleanup(void) {
    unlink(path);
}

void quit(int sig) {
    (void)sig;
    stop = 1;
}

void fail(const char *s) {
    perror(s);
    exit(1);
}


void output(unsigned char *p, ssize_t n) {
    for (ssize_t i = 0; i < n; i++) {
        p[i] = toupper(p[i]);
    }

    while (n > 0) {
        ssize_t k = write(STDOUT_FILENO, p, n);

        if (k < 0 && errno == EINTR) {
            continue;
        }

        if (k <= 0) {
            fail("write");
        }

        p += k;
        n -= k;
    }
}


void submit(int i, int fd) {
    struct aiocb *r = &requests[i];

    memset(r, 0, sizeof(*r));

    r->aio_fildes = fd;
    r->aio_buf = buf[i];
    r->aio_nbytes = BLOCK;
    r->aio_sigevent.sigev_notify = SIGEV_NONE;

    if (aio_read(r) == -1) {
        fail("aio_read");
    }

    pending[i] = r;
}

int main(int argc, char **argv) {

    if (argc < 2 || argc > 4 ||
        (strcmp(argv[1], "sync") &&
         strcmp(argv[1], "aio"))) {

        fprintf(stderr,
                "Usage: %s sync|aio [socket_path [connections]]\n",
                argv[0]);

        return 2;
    }

    int async_mode = !strcmp(argv[1], "aio");

    path = argc >= 3 ? argv[2] : "/tmp/v.saenko_socket";

    int limit = argc == 4 ? atoi(argv[3]) : 0;

    if (argc == 4 && limit <= 0) {
        return 2;
    }

    struct sockaddr_un ad = {0};
    ad.sun_family = AF_UNIX;

    if (strlen(path) >= sizeof(ad.sun_path)) {
        return 2;
    }

    strcpy(ad.sun_path, path);

    struct sigaction sa = {0};
    sa.sa_handler = quit;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    int soc = socket(AF_UNIX, SOCK_STREAM, 0);

    if (soc == -1) {
        fail("socket");
    }

    if (bind(soc, (struct sockaddr *)&ad,
             sizeof(ad)) == -1) {
        fail("bind");
    }

    atexit(cleanup);

    if (listen(soc, MAX) == -1) {
        fail("listen");
    }

    int active = 0;
    int accepted = 0;

    while (!stop &&
           (!limit || accepted < limit || active)) {

        if (fcntl(soc, F_SETFL,
                  active ? O_NONBLOCK : 0) == -1) {
            fail("fcntl");
        }


        if (active < MAX &&
            (!limit || accepted < limit)) {

            int client_soc = accept(soc, NULL, NULL);

            if (client_soc >= 0) {
                int flags = fcntl(client_soc, F_GETFL);

                if (flags == -1 ||
                    fcntl(client_soc, F_SETFL, flags & ~O_NONBLOCK) == -1) {
                    perror("fcntl");
                    close(client_soc);
                    continue;
                }

                if (limit) {
                    accepted++;
                }


                if (async_mode) {
                    int i = 0;

                    while (pending[i]) {
                        i++;
                    }

                    submit(i, client_soc);
                    active++;
                }

                else {
                    while (!stop) {
                        ssize_t size = read(
                            client_soc,
                            buf[0],
                            BLOCK
                        );

                        if (size < 0 && errno == EINTR) {
                            continue;
                        }

                        if (size < 0) {
                            perror("read");
                        }

                        if (size <= 0) {
                            break;
                        }

                        output(buf[0], size);
                    }

                    close(client_soc);
                }

                continue;
            }

            if (errno == EINTR) {
                continue;
            }

            if (errno != EAGAIN &&
                errno != EWOULDBLOCK) {
                fail("accept");
            }
        }

        if (!active) {
            continue;
        }

        struct timespec timeout = {
            .tv_sec = 0,
            .tv_nsec = 2000000
        };

        if (aio_suspend(pending, MAX, &timeout) == -1 &&
            errno != EINTR && errno != EAGAIN) {

            fail("aio_suspend");
        }


        for (int i = 0; i < MAX; i++) {

            if (!pending[i]) {
                continue;
            }

            struct aiocb *r = &requests[i];

            int err = aio_error(r);

            if (err == EINPROGRESS) {
                continue;
            }

            int fd = r->aio_fildes;
            ssize_t size = aio_return(r);


            pending[i] = NULL;

            if (err == EINTR) {
                submit(i, fd);
            }

            else if (err || size <= 0) {

                if (err) {
                    fprintf(stderr, "aio: %s\n",
                            strerror(err));
                }

                close(fd);
                active--;
            }

            else {
                output(buf[i], size);


                submit(i, fd);
            }
        }
    }

    close(soc);

    return 0;
}
