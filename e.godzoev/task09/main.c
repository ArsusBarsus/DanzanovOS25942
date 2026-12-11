#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void){
    pid_t pid = fork();
    int rv;

    switch (pid)
    {
    case -1:
        perror("fork");
        exit(1);

    case 0:
        printf(" CHILD: PID процесса-потомока -- %d\n", getpid());
        printf(" CHILD: PID его родителя -- %d\n", getppid());
        char *args[] = {"cat", "text.txt", NULL};
        execvp("cat", args);
        printf(" CHILD: Выход\n");
        break;
    
    default:
        printf("PARENT: PID процесса-родителя -- %d\n", getpid());
        printf("PARENT: PID его потомка %d\n",pid);
        printf("PARENT: Я ждем, пока потомок не выполнит cat()...\n");
        int status;
        waitpid(pid, &status, 0);
        printf("PARENT: Код возврата потомка:%d\n", WEXITSTATUS(status));
        printf("PARENT: Выход\n");
        break;
    }
}