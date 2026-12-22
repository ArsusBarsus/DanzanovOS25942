#include "common.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int make_socket_address(struct sockaddr_un *address, const char *path)
{
    size_t length = strlen(path);
    if (length == 0) {
        errno = EINVAL;
        return -1;
    }
    if (length >= sizeof(address->sun_path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    memset(address, 0, sizeof(*address));
    address->sun_family = AF_UNIX;
    memcpy(address->sun_path, path, length + 1);
    return 0;
}

int add_status_flags(int fd, int flags)
{
    int current = fcntl(fd, F_GETFL);
    if (current == -1) {
        return -1;
    }
    return fcntl(fd, F_SETFL, current | flags);
}

int accept_client(int listener)
{
    int client;
    do {
        client = accept(listener, NULL, NULL);
    } while (client == -1 && errno == EINTR);
    return client;
}

ssize_t read_retry(int fd, unsigned char *buffer, size_t length)
{
    ssize_t count;
    do {
        count = read(fd, buffer, length);
    } while (count == -1 && errno == EINTR);
    return count;
}

int write_all(int fd, const unsigned char *buffer, size_t length)
{
    while (length > 0) {
        ssize_t count = write(fd, buffer, length);
        if (count == -1) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (count == 0) {
            errno = EIO;
            return -1;
        }
        buffer += count;
        length -= (size_t)count;
    }
    return 0;
}

enum client_input uppercase_client_input(int client)
{
    unsigned char buffer[4096];
    ssize_t count = read_retry(client, buffer, sizeof(buffer));
    if (count == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return INPUT_AGAIN;
        }
        perror("read socket");
        return INPUT_ERROR;
    }
    if (count == 0) {
        return INPUT_EOF;
    }

    for (ssize_t i = 0; i < count; ++i) {
        buffer[i] = (unsigned char)toupper(buffer[i]);
    }
    if (write_all(STDOUT_FILENO, buffer, (size_t)count) == -1) {
        perror("write stdout");
        return OUTPUT_ERROR;
    }
    return INPUT_DATA;
}
