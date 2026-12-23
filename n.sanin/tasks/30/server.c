#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCK_PATH "/tmp/task30.sock"

int main(void) {
    unlink(SOCK_PATH);

    int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sfd < 0) { perror("socket"); return 1; }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); return 1;
    }
    if (listen(sfd, 1) < 0) {
        perror("listen"); return 1;
    }

    int cfd = accept(sfd, NULL, NULL);
    if (cfd < 0) { 
        perror("accept"); 
        return 1; 
    }

    char buf[256];
    ssize_t n;
    while ((n = read(cfd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++)
            buf[i] = (char)toupper((unsigned char)buf[i]);
        write(STDOUT_FILENO, buf, n);
    }

    close(cfd);
    close(sfd);
    unlink(SOCK_PATH);
    return 0;
}
