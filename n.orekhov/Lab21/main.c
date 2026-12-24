#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGQUIT);

    if (sigprocmask(SIG_BLOCK, &signals, NULL) == -1) {
        perror("sigprocmask");
        return EXIT_FAILURE;
    }

    unsigned long count = 0;
    while (1){
        int signo;
        int error = sigwait(&signals, &signo);
        if (error != 0) {
            errno = error;
            perror("sigwait");
            return EXIT_FAILURE;
        }

        if (signo == SIGQUIT) {
            printf("\nКоличество звуковых сигналов: %lu\n", count);
            return EXIT_SUCCESS;
        }

        if (write(STDOUT_FILENO, "\a", 1) == -1) {
            perror("write");
            return EXIT_FAILURE;
        }
        ++count;
    }
}
