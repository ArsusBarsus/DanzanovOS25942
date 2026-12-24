#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>


int main(){
    char buf[128];
    ssize_t n;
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


    if (listen(fd, 1) == -1) {
        perror("listen");
        return 1;
    }

    int client = accept(fd, NULL, NULL);

    if (client == -1) {
        perror("accept");
        return 1;
    }

    while ((n = read(client, buf, sizeof(buf) - 1)) > 0) {
        for (int i = 0; i < n; i++)
            buf[i] = toupper((unsigned char)buf[i]);
        buf[n] = '\0';
        printf("%s", buf);
        fflush(stdout);
    }

    close(client);
    close(fd);
    unlink("socket");


    return 0;
}
