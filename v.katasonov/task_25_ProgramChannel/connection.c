#include <unistd.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(void) {
    int fildes[2];

    if (pipe(fildes) == -1) {    
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        close(fildes[1]);

        char c;
        while (read(fildes[0], &c, 1) == 1) {
            putchar(toupper((unsigned char)c));
        }
        close(fildes[0]);
        fflush(stdout);
        return 0;
    } else {
        close(fildes[0]);

        const char *text = "test TEST lowercase UPPERCASE\n";
        for (const char *ptr = text; *ptr != '\0'; ptr++) {
            if (write(fildes[1], ptr, 1) != 1) {
                perror("write");
                break;
            }
        }

        close(fildes[1]);
        wait(NULL);
    }

    return 0;
}