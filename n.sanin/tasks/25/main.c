#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <ctype.h>

int main(void) {
    int fd[2];
    if (pipe(fd) < 0) { perror("pipe"); return 1; }

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }

    if (pid == 0) {
        close(fd[0]);
        const char *msg =
            "GSDFgfd gfdg dfs gee e 5345 34 52\n"
            "sfdssdffsd: AbCdEfG\n";
        write(fd[1], msg, strlen(msg));
        close(fd[1]);
        _exit(0);
    }

    close(fd[1]);
    char buf[256];
    ssize_t n;
    while ((n = read(fd[0], buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++)
            buf[i] = (char)toupper((unsigned char)buf[i]);
        write(STDOUT_FILENO, buf, n);
    }
    close(fd[0]);

    waitpid(pid, NULL, 0);
    return 0;
}
