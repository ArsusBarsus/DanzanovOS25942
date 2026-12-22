#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

static volatile sig_atomic_t beep_count = 0;
static volatile sig_atomic_t beep_pending = 0;
static volatile sig_atomic_t quit_requested = 0;

void handle_sigint(int sig) {
    (void)sig;
    beep_count++;
    beep_pending = 1;
}

void handle_sigquit(int sig) {
    (void)sig;
    quit_requested = 1;
}

int main(void) {
    struct sigaction sa_int;
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;

    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT");
        return 1;
    }

    struct sigaction sa_quit;
    sa_quit.sa_handler = handle_sigquit;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;

    if (sigaction(SIGQUIT, &sa_quit, NULL) == -1) {
        perror("sigaction SIGQUIT");
        return 1;
    }

    printf("Press Ctrl+C to beep, Ctrl+\\ to quit.\n");
    fflush(stdout);

    while (!quit_requested) {
        pause();

        if (beep_pending) {
            beep_pending = 0;
            write(STDOUT_FILENO, "\a", 1);
        }
    }

    printf("\nTotal beeps: %d\n", (int)beep_count);
    return 0;
}
