/* 
1 часть:
    Создать подпроцесс: 
    Подпроцесс исполняет cat(1) длинного файла
    Родитель вызывает printf(3) и распечатывает текст

2 часть:
    Модифицировать программу, чтобы последняя строка, распечатанная родителем,
    выводилась после завершения подпроцесса (wait(2))
*/

//  #include <unistd.h>
//  int execlp(const char *file, const char *arg, ... /*, (char *) NULL */);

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
    else {
        printf("\n---Parent process text 1---\n");
        printf("---Parent process text 2---\n");
        printf("---Parent process text 3---\n");
        printf("---Parent process text 4---\n");
    }
    return 0;
}