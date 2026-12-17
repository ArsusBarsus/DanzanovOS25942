#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s COMMAND [ARG ...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (child == 0) {
        /* argv[1] becomes argv[0] of the command. */
        execvp(argv[1], &argv[1]);
        int exec_errno = errno;
        perror(argv[1]);
        _exit(exec_errno == ENOENT ? 127 : 126);
    }

    int status;
    pid_t result;
    do {
        result = waitpid(child, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (WIFEXITED(status)) {
        int code = WEXITSTATUS(status);
        printf("Exit code: %d\n", code);
        return code;
    }

    if (WIFSIGNALED(status)) {
        int signum = WTERMSIG(status);
        printf("Terminated by signal %d (shell status: %d)\n",
               signum, 128 + signum);
        return 128 + signum;
    }

    return EXIT_FAILURE;
}
