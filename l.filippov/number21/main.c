
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

volatile sig_atomic_t count = 0;

void handle_sigint(int sig)
{
    count++;
    write(STDOUT_FILENO, "\a", 1);
}

void handle_sigquit(int sig)
{
    char message[100];

    int len = snprintf(message, sizeof(message), "count %d\n", (int)count);

    write(STDOUT_FILENO, message, len);
    exit(0);
}

int main(void)
{

    signal(SIGINT, handle_sigint);
    signal(SIGQUIT, handle_sigquit);


    fflush(stdout);

    while (1) {
        signal(SIGINT, handle_sigint);
        signal(SIGQUIT, handle_sigquit);
        pause();
    }

    return 0;
}
