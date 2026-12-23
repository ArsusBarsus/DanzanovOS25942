#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    const char *file = (argc > 1) ? argv[1] : "/etc/services";
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        execlp("cat", "cat", file, (char *)NULL);
        perror("execlp");
        _exit(127);
    }

    printf("Parent: line 1 (before child output)\n");
    printf("Parent: line 2\n");

    int status;
    if (waitpid(pid, &status, 0) < 0) {
        perror("waitpid");
        return 1;
    }
    printf("Parent: last line (after child finished)\n");

    return 0;
}
