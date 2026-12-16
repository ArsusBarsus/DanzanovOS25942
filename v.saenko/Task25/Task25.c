#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>      
#include <unistd.h>     
#include <sys/wait.h>   

int main() {
    int fd[2]; 

    if (pipe(fd) == -1) {
        perror("error pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("error fork");
        return 1;
    }
    if (pid > 0) {
        close(fd[0]); 
        const char *text = "Hello, World! AbCdEfG 123.\n";
        write(fd[1], text, strlen(text));
        close(fd[1]);
        wait(NULL);
    } else {
        close(fd[1]); 
        char buffer[128];
        ssize_t bytes_read;
        while ((bytes_read = read(fd[0], buffer, sizeof(buffer))) > 0) {
            for (ssize_t i = 0; i < bytes_read; i++) {
                
                buffer[i] = (char)toupper((unsigned char)buffer[i]);
            }
            write(STDOUT_FILENO, buffer, bytes_read);
        }

        close(fd[0]);
        exit(0);
    }
    return 0;
}

