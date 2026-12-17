#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[]){
    pid_t pid = fork();

    if (argc < 2) {
        fprintf(stderr, "Использование: %s <программа> [аргументы...]\n", argv[0]);
        return 1;
    }

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0){
        execvp(argv[1], &argv[1]);
        perror("execvp");
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    printf("Код возврата потомка:%d\n", WEXITSTATUS(status));
}