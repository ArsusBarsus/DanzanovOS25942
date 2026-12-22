#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdlib.h>
#define MAX_LEN 128

int main() {
    int fd[2];
    pid_t pid;
    char buf[MAX_LEN];
    ssize_t n;
    ssize_t i;

    signal(SIGPIPE, SIG_IGN);
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }
    fflush(NULL);
    pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        close(fd[1]);
        while ((n = read(fd[0], buf, sizeof buf)) > 0) {
            for (i = 0; i < n; i++)
                buf[i] = toupper((unsigned char)buf[i]);
            write(STDOUT_FILENO, buf, n);
        }
        close(fd[0]);
        exit(0);
    }
    close(fd[0]);
    printf("вводите текст (Ctrl-D для выхода):\n");
    fflush(stdout);
    while (fgets(buf, sizeof buf, stdin) != NULL) {
        if (write(fd[1], buf, strlen(buf)) == -1) {
            perror("write");
            break;
        }
    }
    close(fd[1]);
    waitpid(pid, NULL, 0);
    return 0;
}

