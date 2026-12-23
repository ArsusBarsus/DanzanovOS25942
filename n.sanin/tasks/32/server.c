#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCK_PATH "/tmp/task32.sock"
#define MAX_CLIENTS 64

static int sfd = -1;
static int clients[MAX_CLIENTS];
static int nclients = 0;
static int wake_pipe[2];

static void sigio_handler(int sig) {
    (void)sig;
    int saved = errno;
    write(wake_pipe[1], "x", 1);
    errno = saved;
}

static int set_async(int fd) {
    int flags = fcntl(fd, F_GETFL);
    if (flags < 0) return -1;
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK | O_ASYNC) < 0) return -1;
    if (fcntl(fd, F_SETOWN, getpid()) < 0) return -1;
    return 0;
}

int main(void) {
    unlink(SOCK_PATH);

    if (pipe(wake_pipe) < 0) { 
        perror("pipe"); return 1; 
    }
    fcntl(wake_pipe[0], F_SETFL, O_NONBLOCK);
    fcntl(wake_pipe[1], F_SETFL, O_NONBLOCK);

    sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sfd < 0) { perror("socket"); return 1; }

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

    if (set_async(sfd) < 0) { 
        perror("set_async"); return 1; 
    }

    struct sigaction sa;
    sa.sa_handler = sigio_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGIO, &sa, NULL) < 0) {
        perror("sigaction"); return 1;
    }

    for (;;) {
        char tmp[64];
        read(wake_pipe[0], tmp, sizeof(tmp));

        for (;;) {
            int cfd = accept(sfd, NULL, NULL);
            if (cfd < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    break;
                break;
            }
            if (nclients < MAX_CLIENTS && set_async(cfd) == 0) {
                clients[nclients++] = cfd;
            } else {
                close(cfd);
            }
        }

        for (int i = 0; i < nclients; i++) {
            char buf[256];
            ssize_t n;
            while ((n = read(clients[i], buf, sizeof(buf))) > 0) {
                for (ssize_t j = 0; j < n; j++)
                    buf[j] = (char)toupper((unsigned char)buf[j]);
                write(STDOUT_FILENO, buf, n);
            }
            if (n == 0 ||
                (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) {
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
