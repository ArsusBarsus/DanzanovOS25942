#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <strings.h>
#include <ctype.h>
#include <poll.h>

#define BACKLOG 5
#define POLL_LENGTH (BACKLOG + 1)

int addConnection(struct pollfd *poll_list, int fd) {
    int result = -1;

    for (int i = 1; i < POLL_LENGTH; i++) {
        if (poll_list[i].fd < 0) {
            poll_list[i].fd = fd;
            poll_list[i].events = POLLIN | POLLPRI;
            result = 0;
            break;
        }
    }
    return result;
}

char *socket_path = "./socket";

int main() {
    char buf[100];
    int fd, cl, rc;

    fd = socket(AF_UNIX, SOCK_STREAM, 0);

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    unlink(socket_path);
    bind(fd, (struct sockaddr *) &addr, sizeof(addr));
    listen(fd, BACKLOG);

    struct pollfd poll_fds[POLL_LENGTH];

    for (int i = 0; i < POLL_LENGTH; i++) {
        poll_fds[i].fd = -1;
        poll_fds[i].events = POLLIN | POLLPRI;
    }

    poll_fds[0].fd = fd;

    while (1) {
        poll(poll_fds, POLL_LENGTH, -1);

        if ((poll_fds[0].revents & POLLIN) || (poll_fds[0].revents & POLLPRI)) {
            cl = accept(fd, NULL, NULL);
            addConnection(poll_fds, cl);
        }

        for (int i = 1; i < POLL_LENGTH; i++) {
            if (poll_fds[i].fd < 0) continue;

            int cur_desc = poll_fds[i].fd;

            if ((poll_fds[i].revents & POLLIN) || (poll_fds[i].revents & POLLPRI)) {
                rc = read(cur_desc, buf, sizeof(buf));

                if (rc > 0) {
                    for (int j = 0; j < rc; j++) {
                        buf[j] = toupper(buf[j]);
                        printf("%c", buf[j]);
                    }
                } else if (rc == 0) {
                    close(cur_desc);
                    poll_fds[i].fd = -1;
                }
            }
        }
    }
}