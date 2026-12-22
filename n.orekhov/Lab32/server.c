#ifdef __sun
#define __EXTENSIONS__ 1
#define _POSIX_C_SOURCE 200809L
#define _POSIX_PTHREAD_SEMANTICS 1
#else
#define _GNU_SOURCE
#endif
#include "common.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef __sun
#include <sys/file.h>
#endif
#include <unistd.h>

struct client {
    int fd;
    struct client *next;
};

static int enable_notifications(int fd)
{
    if (fcntl(fd, F_SETOWN, getpid()) == -1) {
        return -1;
    }
#ifdef __sun
    return add_status_flags(fd, O_NONBLOCK | FASYNC);
#else
    return add_status_flags(fd, O_NONBLOCK | O_ASYNC);
#endif
}

static void remove_client(struct client **link)
{
    struct client *client = *link;
    *link = client->next;
    close(client->fd);
    free(client);
}

int serve(int listener)
{
    sigset_t notifications;
    sigemptyset(&notifications);
    sigaddset(&notifications, SIGIO);
    if (sigprocmask(SIG_BLOCK, &notifications, NULL) == -1) {
        perror("sigprocmask SIGIO");
        return -1;
    }
    if (enable_notifications(listener) == -1) {
        perror("fcntl listener SIGIO");
        return -1;
    }

    struct client *clients = NULL;
    for (;;) {
        int progress = 0;
        int fd = accept_client(listener);
        if (fd >= 0) {
            if (enable_notifications(fd) == -1) {
                perror("fcntl client SIGIO");
                close(fd);
                break;
            }
            struct client *client = malloc(sizeof(*client));
            if (client == NULL) {
                perror("malloc");
                close(fd);
                break;
            }
            *client = (struct client){.fd = fd, .next = clients};
            clients = client;
            progress = 1;
        } else if (errno == ECONNABORTED) {
            progress = 1;
        } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("accept");
            break;
        }

        struct client **link = &clients;
        while (*link != NULL) {
            enum client_input input = uppercase_client_input((*link)->fd);
            if (input == OUTPUT_ERROR) {
                goto failure;
            }
            if (input != INPUT_AGAIN) {
                progress = 1;
            }
            if (input == INPUT_EOF || input == INPUT_ERROR) {
                remove_client(link);
            } else {
                link = &(*link)->next;
            }
        }


        if (!progress) {
            int signal_number;
            int error = sigwait(&notifications, &signal_number);
            if (error != 0) {
                errno = error;
                perror("sigwait");
                break;
            }
        }
    }

failure:
    while (clients != NULL) {
        remove_client(&clients);
    }
    return -1;
}
