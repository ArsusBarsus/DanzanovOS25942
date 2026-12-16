

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    pid_t pid = fork();

    if (pid < 0) {
        fprintf(stderr, "fork failed\n");
        exit(1);
    } else if (pid == 0) {
        char* buffer = (char*) calloc(0,1024);
        for (int i = 2; i < argc; ++i) {
            strcat(buffer, argv[i]);
            strcat(buffer, " ");
        }
        printf("%s %s\n",argv[1], buffer);

        execlp(argv[1],buffer,NULL);

        printf("DONE\n");
        // execl(argv[1],argv,NULL);
    } else {
        wait(NULL);
        printf("Done child support\n");
    }

}