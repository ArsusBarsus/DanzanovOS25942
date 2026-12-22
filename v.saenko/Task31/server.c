#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <poll.h>
#include <errno.h>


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


    if (listen(soc, 10) == -1) {
        perror("listen error");
        close(soc);
        unlink(ad.sun_path);
        return 1;
    }

    
    struct pollfd fds[11];

    int descs = 1;


    fds[0].fd = soc;
    fds[0].events = POLLIN;

    while (1) {
        int res = poll(fds, descs, -1);
        if (res == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll error");
            break;
        }

        if (fds[0].revents & (POLLIN)) {

            int client_soc = accept(soc, NULL, NULL);
            if (client_soc == -1) {
                perror("accept error");
                continue;
            }

            if (descs < 11) {
                fds[descs].fd = client_soc;
                fds[descs].events = POLLIN;
                fds[descs].revents = 0;
                descs += 1;
            } else {
                close(client_soc);
            }
        }



        for (int i = 1; i < descs; i++) {
            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                char got[1024];
                ssize_t size;
                size = read(fds[i].fd, got, sizeof(got));
            
        


                if (size > 0) {

                

                    for (int j = 0; j < size; j++) {
                        got[j] = toupper((unsigned char) got[j]);
                        

                    }

                    write(STDOUT_FILENO, got, size);

                } else {
                    if (size == -1) {
                        if (errno == EINTR) {
                            continue;
                        }
                        perror("read error");
                    }

                    close(fds[i].fd);
                    fds[i] = fds[descs - 1];
                    descs--;
                    i--;
                    
                    
                }
                

        

            } 

        }

    }


    

    for (int i = 1; i < descs; i++) {
        close(fds[i].fd);
    }

    close(soc);
    unlink(ad.sun_path);

    return 1;
}

