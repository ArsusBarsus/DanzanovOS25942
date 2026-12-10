#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int fd[2]; // pipefd[0] — чтение, pipefd[1] — запись
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        close(fd[1]);

        char ch;
        while (read(fd[0], &ch, 1) > 0) {
            printf("%c", toupper((unsigned char)ch));
        }
        putchar('\n');

        close(fd[0]);
        exit(0);
    } else {
        close(fd[0]);

        const char *text = "some line without big letter";
        if (write(fd[1], text, strlen(text)) == -1) {
            perror("write");
            close(fd[1]);
            return 1;
        }

        close(fd[1]);
        wait(NULL);
    }

    return 0;
}
