#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>

#define SOCK_PATH "/tmp/task31.sock"
#define MAX_CLIENTS 64

int main(void) {
    unlink(SOCK_PATH);

    int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sfd < 0) { 
        perror("socket"); return 1; 
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); return 1;
    }
    if (listen(sfd, 16) < 0) {
        perror("listen"); return 1;
    }

    int clients[MAX_CLIENTS];
    int nclients = 0;

    for (;;) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sfd, &rfds);
        int maxfd = sfd;

        for (int i = 0; i < nclients; i++) {
            FD_SET(clients[i], &rfds);
            if (clients[i] > maxfd) maxfd = clients[i];
        }

        if (select(maxfd + 1, &rfds, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }

        if (FD_ISSET(sfd, &rfds)) {
            int cfd = accept(sfd, NULL, NULL);
            if (cfd >= 0) {
                if (nclients < MAX_CLIENTS) {
                    clients[nclients++] = cfd;
                } else {
                    close(cfd);
                }
            }
        }

        for (int i = 0; i < nclients; i++) {
            if (!FD_ISSET(clients[i], &rfds))
                continue;

            char buf[256];
            ssize_t n = read(clients[i], buf, sizeof(buf));
            if (n > 0) {
                for (ssize_t j = 0; j < n; j++)
                    buf[j] = (char)toupper((unsigned char)buf[j]);
                write(STDOUT_FILENO, buf, n);
            } else {
                close(clients[i]);
                clients[i] = clients[--nclients];
                i--;
            }
        }
    }

    close(sfd);
    unlink(SOCK_PATH);
    return 0;
}
