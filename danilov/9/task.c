#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>



int main() {

    pid_t pid = fork();
    if (pid == 0){
        execlp("cat", "cat", "long.txt", (char *)0);
        perror("cat"); 
        exit(127);
    }
    printf("parent pid=%d\n", getpid());

    printf("parent string\n");

    int status;
    waitpid(pid, &status, 0);


    printf("parent string\n");


    return 0;
}
