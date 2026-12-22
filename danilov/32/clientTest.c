#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char *argv[]){
    char buf[128];


    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fd == -1){
        perror("socket");
        return 1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr)); 
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "socket");


    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("connect");
        return 1;
    }


    for (int i = 0; i < atoi(argv[1]); i++) {
        if (write(fd, argv[2], strlen(argv[2])) == -1) {
            perror("write");
            break;
        }
    }

    close(fd);
    
    return 0;
}
