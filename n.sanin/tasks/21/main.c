#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

static volatile sig_atomic_t sig_count = 0;

static void on_sigint(int sig)
{
    (void)sig;
    sig_count++;
    write(STDOUT_FILENO, "\a", 1);
}

static void on_sigquit(int sig){
    (void)sig;
    char buf[64];
    int n = snprintf(buf, sizeof(buf), "\nSIGINT count: %d\n", (int)sig_count);
    write(STDOUT_FILENO, buf, n);
    _exit(0);
}

int main(void){
    printf("for my computer: press ctrl+c for sound, ctrl+\ to quit\n")
    struct sigaction sa;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    sa.sa_handler = on_sigint;
    sigaction(SIGINT, &sa, NULL);

    sa.sa_handler = on_sigquit;
    sigaction(SIGQUIT, &sa, NULL);

    for (;;)
        pause();

    return 0;
}
