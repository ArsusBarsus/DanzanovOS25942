#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

void run_client(int id) {
    int soc = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un ad = {0};
    ad.sun_family = AF_UNIX;
    strcpy(ad.sun_path, "/tmp/v.saenko_socket");

    if (connect(soc, (struct sockaddr *)&ad, sizeof(ad)) == -1) {
        perror("connect");
        return;
    }

    char msg[128];
    for (int m = 1; m <= 3; m++) {
        int len = snprintf(msg, sizeof(msg), "hello from client %d (msg %d)\n", id, m);
        write(soc, msg, len);
        usleep(200000);
    }
    close(soc);
}

int main() {
    int clients_count = 12; 
    for (int i = 1; i <= clients_count; i++) {
        if (fork() == 0) {
            run_client(i);
            return 0;
        }
    }
    while (wait(NULL) > 0);
    return 0;
}
