#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

int count = 0;

void cycle(int sig){
    if (sig == SIGQUIT) {
        printf("\nTOTAL NUMBER OF SIGNALS: %d\n", count);
        exit(0);
    }
    write(fileno(stdout), "\a", 1);
    count++;

    signal(sig, cycle);
}


int main() {

    signal(SIGINT, cycle);
    signal(SIGQUIT, cycle);

    while(1)
        pause();

    return 0;
}
