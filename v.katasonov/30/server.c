#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char *socket_path = "./socket";

int main(void) {
    char buf[100];
    int fd, cl, rc;

    if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
        perror("socket error");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    unlink(socket_path);

    while ((rc = read(cl, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < rc; i++) {
            buf[i] = (char) toupper((unsigned char) buf[i]);
            printf("%c", buf[i]);
        }
    }

    if (rc == -1) {
        perror("read");
    } else {
        printf("\nEOF reached, closing connection\n");
    }

    close(cl);               
    close(fd);               
    unlink(socket_path);     

    return 0;                
}