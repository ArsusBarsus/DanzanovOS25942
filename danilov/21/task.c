#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

int count;

void on_signal(int sig) {
    char s[12];
    int i = 0;
    int n;

    signal(sig, SIG_IGN);
    if (sig == SIGINT) {
        count++;
        write(STDOUT_FILENO, "\a", 1);
    } else if (sig == SIGQUIT) {
        n = count;
        do {
            s[i++] = '0' + n % 10;
            n /= 10;
        } while (n > 0);
        write(STDOUT_FILENO, "count = ", 8);
        while (i > 0)
            write(STDOUT_FILENO, &s[--i], 1);
        write(STDOUT_FILENO, "\n", 1);
        exit(0);
    }
    signal(sig, on_signal);
}

int main() {
    signal(SIGINT, on_signal);
    signal(SIGQUIT, on_signal);

    while (1)
        pause();
}

