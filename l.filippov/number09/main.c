#include <sys/types.h>
#include <sys/wait.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        exit(1);
    } else if (pid == 0) {
        // system("cat bigFile.txt");

        execlp("cat", "bigFile.txt",NULL);

        // for (int i = 0; i < 10; ++i) {
        //     printf("Some down process \n");
        //     sleep(1);
        // }

        perror("execlp failed\n");

        exit(1);
    } else {
        printf("PID: %d, childs PID : %d\n", getpid(), pid);


        wait(NULL); // результат работы дочернего процесса, null - любой
        // waitpid(pid, NULL, 0); // выбор определённого процесса, действие после выполнения процесса, способ остоновки
        // waitid(P_PID, getpid(), NULL,WEXITED); // Расширенный контроль, определённый Процесс, с определёным способом завершения, с подробным получением данных

        return 0;
    }
}
