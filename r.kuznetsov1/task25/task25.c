#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/wait.h>

int main(void) {
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        close(pipefd[1]);

        char buf[1024];
        ssize_t n;
        long total_chars = 0;

        while ((n = read(pipefd[0], buf, sizeof(buf) - 1)) > 0) {
            buf[n] = '\0';
            total_chars += n;

            for (ssize_t i = 0; i < n; i++) {
                buf[i] = (char)toupper((unsigned char)buf[i]);
            }
            printf("%s", buf);
            fflush(stdout);
        }

        printf("\n[child] total characters received: %ld\n", total_chars);
        fflush(stdout);

        close(pipefd[0]);
        exit(EXIT_SUCCESS);
    } else {
        close(pipefd[0]);

        printf("[parent] pipe established, enter text (empty line or ctrl+d to quit):\n");

        char line[1024];
        while (1) {
            printf("> ");
            fflush(stdout);

            if (fgets(line, sizeof(line), stdin) == NULL) {
                printf("\n[parent] eof, finishing input\n");
                break;
            }

            size_t len = strlen(line);
            if (len > 0 && line[len - 1] == '\n') {
                line[len - 1] = '\0';
                len--;
            }

            if (len == 0) {
                printf("[parent] empty line, finishing input\n");
                break;
            }

            line[len] = '\n';
            line[len + 1] = '\0';
            if (write(pipefd[1], line, len + 1) == -1) {
                perror("write");
                break;
            }
        }

        close(pipefd[1]);
        wait(NULL);
        printf("[parent] child finished, exiting\n");
    }

    return 0;
}
