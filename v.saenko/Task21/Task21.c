#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

volatile sig_atomic_t ctrl_c_detected = 0;
volatile sig_atomic_t exit_detected = 0;

void handle_sigint(int sig) {
    (void)sig;
    ctrl_c_detected = 1;
}


void handle_sigquit(int sig) {
    (void)sig;
    exit_detected = 1;
}

int main() {
    struct sigaction sa_int, sa_quit;

    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction sigint error"); 
        return 1;
    }

    sa_quit.sa_handler = handle_sigquit;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;
    if (sigaction(SIGQUIT, &sa_quit, NULL) == -1) {
        perror("sigaction sigquit error");
        return 1;
    }

    int beep_count = 0;
    while (1) {
        pause();

        if (ctrl_c_detected) {
            ctrl_c_detected = 0;
            beep_count++;
            printf("\a"); 
            fflush(stdout); 
        }
        if (exit_detected) {
            printf("\ngot sigquit. count: %d\n", beep_count);
            break; 
        }
    }
    return 0;
}

