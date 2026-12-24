#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int no_wait = argc > 1 && strcmp(argv[1], "--no-wait") == 0;
    if (argc != 2 + no_wait) {
        fprintf(stderr, "Использование: %s [--no-wait] файл\n", argv[0]);
        return EXIT_FAILURE;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }
    if (child == 0) {
        execlp("cat", "cat", "--", argv[1 + no_wait], (char *)NULL);
        perror("cat");
        _exit(1);
    }

    printf("Родитель: дочерний процесс запущен.\n");
    fflush(stdout);

    int status;
    if (!no_wait) {
        pid_t result;
        do {
            result = waitpid(child, &status, 0);
        } while (result == -1 && errno == EINTR);

        if (result == -1) {
            perror("waitpid");
            return EXIT_FAILURE;
        }
    }

    printf("Родитель: последняя строка.\n");

    if (no_wait) {
        return EXIT_SUCCESS;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : EXIT_FAILURE;
}
