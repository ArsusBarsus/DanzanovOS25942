#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int main() {
    int soc;
    if ((soc = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
        perror("Creation error");
        return 1;
    }


    struct sockaddr_un ad;
    memset(&ad, 0, sizeof(ad));
    ad.sun_family = AF_UNIX;
    strcpy(ad.sun_path, "/tmp/v.saenko_socket");

    if (connect(soc, (struct sockaddr *) &ad, sizeof(ad)) == -1) {
        perror("connect error");
        close(soc);
        return 1;
    }


    char sent[1024];

    ssize_t size;

    while ((size = read(STDIN_FILENO, sent, sizeof(sent)) )> 0) {


        write(soc, sent, size);
    }


    if (size == -1) {
        perror("read error");
    }

    close(soc);





    return size == -1 ? 1 : 0;
}

