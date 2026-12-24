#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <unistd.h>
#include <signal.h>

static volatile sig_atomic_t beeps;
static volatile sig_atomic_t quit;

static void on_int(int sig) {
    (void)sig;
    beeps++;
    write(STDOUT_FILENO, "\a", 1);
}

static void on_quit(int sig) {
    (void)sig;
    quit = 1;
}

int main(void) {
    struct sigaction sa;
    sigset_t mask;
    sigset_t old;

    sa.sa_handler = on_int;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        return 1;
    }

    sa.sa_handler = on_quit;

    if (sigaction(SIGQUIT, &sa, NULL) == -1) {
        return 1;
    }

    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGQUIT);

    if (sigprocmask(SIG_BLOCK, &mask, &old) == -1) {
        return 1;
    }

    while (!quit) {
        sigsuspend(&old);
    }

    sigprocmask(SIG_SETMASK, &old, NULL);

    printf("beeps: %ld\n", (long)beeps);

    return 0;
}