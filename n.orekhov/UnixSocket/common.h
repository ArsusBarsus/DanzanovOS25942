#ifndef UNIX_SOCKET_COMMON_H
#define UNIX_SOCKET_COMMON_H

#include <sys/types.h>
#include <sys/un.h>

enum client_input {
    INPUT_DATA,
    INPUT_AGAIN,
    INPUT_EOF,
    INPUT_ERROR,
    OUTPUT_ERROR
};

int make_socket_address(struct sockaddr_un *address, const char *path);
int add_status_flags(int fd, int flags);
int accept_client(int listener);
ssize_t read_retry(int fd, unsigned char *buffer, size_t length);
int write_all(int fd, const unsigned char *buffer, size_t length);
enum client_input uppercase_client_input(int client);
int serve(int listener);

#endif
