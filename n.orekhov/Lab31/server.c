#include "common.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int add_channel(struct pollfd **channels, size_t *count, size_t *capacity, int fd)
{
    if (*count == *capacity) {
        if (*capacity > SIZE_MAX / 2 / sizeof(**channels)) {
            errno = ENOMEM;
            return -1;
        }
        size_t new_capacity = *capacity == 0 ? 16 : *capacity * 2;
        struct pollfd *new_channels = realloc(*channels, new_capacity * sizeof(*new_channels));
        if (new_channels == NULL) {
            return -1;
        }
        *channels = new_channels;
        *capacity = new_capacity;
    }
    (*channels)[(*count)++] = (struct pollfd){.fd = fd, .events = POLLIN};
    return 0;
}

int serve(int listener)
{
    if (add_status_flags(listener, O_NONBLOCK) == -1) {
        perror("fcntl listener");
        return -1;
    }

    struct pollfd *channels = NULL;
    size_t count = 0;
    size_t capacity = 0;
    if (add_channel(&channels, &count, &capacity, listener) == -1) {
        perror("realloc");
        return -1;
    }

    for (;;) {
        if (poll(channels, count, -1) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            break;
        }

        for (size_t i = 1; i < count;) {
            if (channels[i].revents == 0) {
                ++i;
                continue;
            }

            enum client_input input = uppercase_client_input(channels[i].fd);
            if (input == OUTPUT_ERROR) {
                goto failure;
            }
            if (input == INPUT_EOF || input == INPUT_ERROR) {
                close(channels[i].fd);
                channels[i] = channels[--count];
            } else {
                ++i;
            }
        }

        if (channels[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fputs("Ошибка слушающего сокета\n", stderr);
            break;
        }
        if (channels[0].revents & POLLIN) {
            int client = accept_client(listener);
            if (client == -1) {
                if (errno == EAGAIN || errno == EWOULDBLOCK || errno == ECONNABORTED) {
                    continue;
                }
                perror("accept");
                break;
            }
            if (add_status_flags(client, O_NONBLOCK) == -1) {
                perror("fcntl client");
                close(client);
                break;
            }
            if (add_channel(&channels, &count, &capacity, client) == -1) {
                perror("realloc");
                close(client);
                break;
            }
        }
    }

failure:
    for (size_t i = 1; i < count; ++i) {
        close(channels[i].fd);
    }
    free(channels);
    return -1;
}
