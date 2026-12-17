#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int no_wait = argc == 3 && strcmp(argv[1], "--no-wait") == 0;
    if (argc != 2 && !no_wait) {
        fprintf(stderr, "Usage: %s [--no-wait] FILE\n", argv[0]);
        return EXIT_FAILURE;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (child == 0) {
        execlp("cat", "cat", "--", argv[argc - 1], (char *)NULL);
        perror("cat");
        _exit(127);
    }

    printf("Parent: child started.\n");
    if (no_wait)
        printf("Parent: last message.\n");
    fflush(stdout);

    int status;
    pid_t result;
    do {
        result = waitpid(child, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (!no_wait)
        printf("\nParent: last message.\n");

    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return EXIT_FAILURE;
}
