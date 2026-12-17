#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <getopt.h>

int main() {

    pid_t pid = fork();
    if (pid == 0) {
        execlp("cat", "cat", "test.txt", (char *) NULL); 
    }
    else if (pid > 0){
        printf("---Parent process text 1---\n");
        printf("---Parent process text 2---\n");
        printf("---Parent process text 3---\n");
        wait(NULL);
        printf("\n---Parent process text 4---\n");
    }
    return 0;
}