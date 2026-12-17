#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <ctype.h>
#include <string.h>

int main(int argc, char *argv[]) {
    int fd[2];
    pid_t proc;

    if (pipe(fd) == -1) {
        perror("pipe failed");
        exit(1);
    }

    proc = fork();

    if (proc < 0) {
        perror("fork failed");
        exit(1);
    }

    if (proc > 0) {     // parent
        close(fd[0]);

        for(int i = 1; i < argc; i++){
            write(fd[1], argv[i], strlen(argv[i]));
            write(fd[1], " ", 1);
        }
        write(fd[1], "\n", 1);
        
        close(fd[1]);
        wait(NULL);
    }

    else {              // child
        close(fd[1]);

        char ch;

        while(read(fd[0], &ch, 1) > 0)
            putchar(toupper((unsigned char)ch));

        close(fd[0]);    
    }

    return 0;
}
