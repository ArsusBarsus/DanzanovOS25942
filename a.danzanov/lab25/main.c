#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#define BUF_SIZE 256

int main(void) {
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return 1;
    }

    if (pid == 0) {
        /* Дочерний процесс (читатель): закрываем конец для записи */
        close(pipefd[1]);

        char buf[BUF_SIZE];
        ssize_t n;
        while ((n = read(pipefd[0], buf, sizeof(buf))) > 0) {
            for (ssize_t i = 0; i < n; i++) {
                buf[i] = (char)toupper((unsigned char)buf[i]);
            }
            if (write(STDOUT_FILENO, buf, (size_t)n) == -1) {
                perror("write stdout");
                close(pipefd[0]);
                _exit(1);
            }
        }

        if (n == -1) {
            perror("read pipe");
            close(pipefd[0]);
            _exit(1);
        }

        close(pipefd[0]);
        _exit(0);
    }

    /* Родительский процесс (писатель): закрываем конец для чтения */
    close(pipefd[0]);

    const char *message = "Hello, Solaris Pipe! Mixed Case Text: AbCdEfG 123.\n";
    size_t msg_len = strlen(message);

    if (write(pipefd[1], message, msg_len) == -1) {
        perror("write pipe");
        close(pipefd[1]);
        waitpid(pid, NULL, 0);
        return 1;
    }

    /* Закрываем конец записи, чтобы дочерний процесс получил EOF */
    close(pipefd[1]);

    if (waitpid(pid, NULL, 0) == -1) {
        perror("waitpid");
        return 1;
    }

    return 0;
}
