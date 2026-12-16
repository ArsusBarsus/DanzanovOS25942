#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

static volatile sig_atomic_t beep_count = 0;
static volatile sig_atomic_t beep_enabled = 1;

void sigint_handler(int sig) {
    (void)sig;
    if (beep_enabled) {
        write(STDOUT_FILENO, "\a", 1);
        beep_count++;
    }
}

void sigtstp_handler(int sig) {
    (void)sig;
    beep_enabled = !beep_enabled;
    if (beep_enabled) {
        write(STDOUT_FILENO, "\n[beeper on]\n", 13);
    } else {
        write(STDOUT_FILENO, "\n[beeper off]\n", 14);
    }
}

void sigquit_handler(int sig) {
    (void)sig;
    char buffer[128];
    int len = snprintf(buffer, sizeof(buffer),
                       "\ntotal beeps: %d\nprogram terminated by SIGQUIT\n",
                       (int)beep_count);
    if (len > 0 && (size_t)len < sizeof(buffer)) {
        write(STDOUT_FILENO, buffer, (size_t)len);
    }
    _exit(EXIT_SUCCESS);
}

int main(void) {
    struct sigaction sa_int, sa_tstp, sa_quit;

    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT");
        return 1;
    }

    memset(&sa_tstp, 0, sizeof(sa_tstp));
    sa_tstp.sa_handler = sigtstp_handler;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = SA_RESTART;
    if (sigaction(SIGTSTP, &sa_tstp, NULL) == -1) {
        perror("sigaction SIGTSTP");
        return 1;
    }

    memset(&sa_quit, 0, sizeof(sa_quit));
    sa_quit.sa_handler = sigquit_handler;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;
    if (sigaction(SIGQUIT, &sa_quit, NULL) == -1) {
        perror("sigaction SIGQUIT");
        return 1;
    }

    printf("beeper started\n");
    printf("press ctrl+c  - beep (if enabled)\n");
    printf("press ctrl+z  - toggle beeper on/off\n");
    printf("press ctrl+\\ - exit with count\n");
    printf("waiting for signals...\n");
    fflush(stdout);

    while (1) {
        pause();
    }

    return 0;
}
