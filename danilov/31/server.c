#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <poll.h>

int main(){
    char buf[128];
    ssize_t n;
    struct pollfd fds[32];


    for (int i = 0; i < 32; i++)
        fds[i].fd = -1;

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fd == -1){
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr)); 
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "socket");
    
    unlink("socket");


    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("bind");
        return 1;
    }


    if (listen(fd, 5) == -1) {
        perror("listen");
        return 1;
    }

    fds[0].fd = fd;
    fds[0].events = POLLIN;
    fds[0].revents = 0;
    int cnt = 0;

    while (1){
        poll(fds, 32, -1);
        if (fds[0].revents & POLLIN){
            int client = accept(fd, NULL, NULL);
            if (client == -1){
                perror("accept");
                return 1;
            }
            if (cnt == 31){
                close(client);
            }
            else {
                for (int i = 1; i < 32; i ++){
                    if (fds[i].fd == -1){
                        fds[i].fd = client;
                        fds[i].events = POLLIN;
                        cnt++;
                        break;
                    }
                }
            }
            
        }

        for (int i = 1; i < 32; i++){
            if (fds[i].fd == -1){
                continue;
            }
            if (fds[i].revents == 0){
                continue;
            }
            if (fds[i].revents & POLLIN){
                n = read(fds[i].fd, buf, sizeof(buf));
                if (n > 0){
                    for (int i = 0; i < n; i++)
                        buf[i] = toupper((unsigned char)buf[i]);
                    buf[n] = '\0';
                    printf("%s", buf);
                    fflush(stdout);
                } else if (n == 0){
                    close(fds[i].fd);
                    fds[i].fd = -1;
                    cnt--;
                } else {
                    perror("read");
                    close(fds[i].fd);
                    fds[i].fd = -1;
                    cnt--;
                }
            }
        }
    }


    return 0;
}
