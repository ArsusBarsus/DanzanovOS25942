#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Not enough arguments\n");
        return 0;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork error");
        return 1;
    } else if (pid == 0) {
        execvp(argv[1], &argv[1]);

        perror("error loading");
        exit(127);
    } else {
        int status;
        if (waitpid(pid, &status, 0) < 0) {
            perror("waitpid error");
            return 1;
        }
        if (WIFEXITED(status)) {
            int exit_code =  WEXITSTATUS(status);
            printf("end code: %d\n", exit_code);
        } else if (WIFSIGNALED(status)) {
            printf("process ended with signal: %d\n", WTERMSIG(status));
        }
    }

    return 0;
}
