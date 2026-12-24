#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

static int send_empty_lines(FILE *input, int byte, FILE *counter)
{
    enum { EMPTY, CR_ONLY, HAS_TEXT } line = EMPTY;
    for (; byte != EOF; byte = fgetc(input)) {
        if (byte == '\n') {
            if (line != HAS_TEXT && fputc('\n', counter) == EOF) {
                return -1;
            }
            line = EMPTY;
        } else {
            line = (line == EMPTY && byte == '\r') ? CR_ONLY : HAS_TEXT;
        }
    }
    return ferror(input) ? -1 : 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s файл\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *input = fopen(argv[1], "r");
    if (input == NULL) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    int byte = fgetc(input);
    if (ferror(input)) {
        perror(argv[1]);
        fclose(input);
        return EXIT_FAILURE;
    }
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        fclose(input);
        return EXIT_FAILURE;
    }

    FILE *counter = popen("wc -l", "w");
    if (counter == NULL) {
        perror("popen");
        fclose(input);
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;
    if (send_empty_lines(input, byte, counter) == -1) {
        perror(ferror(input) ? argv[1] : "wc -l");
        result = EXIT_FAILURE;
    } else if (fflush(counter) == EOF) {
        perror("wc -l");
        result = EXIT_FAILURE;
    }
    fclose(input);

    int status = pclose(counter);
    if (status == -1) {
        perror("pclose");
        return EXIT_FAILURE;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fputs("Ошибка при выполнении wc -l\n", stderr);
        return EXIT_FAILURE;
    }
    return result;
}
