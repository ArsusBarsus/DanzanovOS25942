#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

int main() {
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        return 1;
    } else if (pid == 0) {
        execlp("cat", "cat", "file.txt", NULL);
        perror("cat error");
        return 1;
    } else {
        wait(NULL);
        printf("\npid process ended\n");
    }
    return 0;

}
