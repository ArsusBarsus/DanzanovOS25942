#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    const char *filename = (argc > 1) ? argv[1] : "/etc/services";

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        execlp("cat", "cat", filename, (char *)NULL);
        perror("fork");
        _exit(1);
    }

    printf("Parent: waiting for child (PID %ld)...\n", (long)pid);
    fflush(stdout);

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return 1;
    }

    printf("\nParent: child finished. This is the last line\n");
    return 0;
}

