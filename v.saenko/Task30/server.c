#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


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
    unlink(ad.sun_path);



    if (bind(soc, (struct sockaddr *) &ad, sizeof(ad)) == -1) {
        perror("bind error");
        close(soc);
        return 1;
    }


    if (listen(soc, 1) == -1) {
        perror("listen error");
        close(soc);
        unlink(ad.sun_path);
        return 1;
    }

    
    int client_soc = accept(soc, NULL, NULL);
    if (client_soc == -1) {
        perror("accept error");
        close(soc);
        unlink(ad.sun_path);
        return 1;
    }



    char got[1024];
    ssize_t res;
    while ((res = read(client_soc, got, sizeof(got))) > 0) {
        for (int i = 0; i < res; i++) {
            unsigned char new = got[i];
            got[i] = toupper(new);


        }
        write(STDOUT_FILENO, got, res);
    }



    if (res == -1) {
        perror("read error");
    }

    close(client_soc);
    close(soc);
    unlink(ad.sun_path);

    return res == -1 ? 1 : 0;
}

