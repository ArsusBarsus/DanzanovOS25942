/* Task 27. Empty lines are selected by grep and counted by wc -l. */
#include "process_compat.h"

#ifdef _WIN32
/* Keep any remaining literal CR: CRLF has already been normalized in C. */
#define EMPTY_FILTER "grep -U '^$' | wc -l"
#else
#define EMPTY_FILTER "grep '^$' | wc -l"
#endif

int main(int argc, char **argv)
{
    FILE *input, *counter;
    int ch, pending_cr = 0, failed = 0, command_status;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s text-file\n", argv[0]);
        return EXIT_FAILURE;
    }
    input = fopen(argv[1], "rb");
    if (input == NULL) {
        perror("fopen");
        return EXIT_FAILURE;
    }

    printf("Empty lines: ");
    if (fflush(stdout) == EOF) {
        fclose(input);
        return EXIT_FAILURE;
    }
    counter = open_unix_command(
        "command -v grep >/dev/null && command -v wc >/dev/null && "
        EMPTY_FILTER);
    if (counter == NULL) {
        perror("popen");
        fclose(input);
        return EXIT_FAILURE;
    }

    /* Normalize CRLF to LF. A lone CR remains part of a nonempty line.
     * The file name is never included in the shell command.
     * This program does not calculate the count itself: wc does that.
     */
    while ((ch = fgetc(input)) != EOF) {
        if (pending_cr && ch != '\n') {
            if (fputc('\r', counter) == EOF) { failed = 1; break; }
        }
        pending_cr = (ch == '\r');
        if (!pending_cr && fputc(ch, counter) == EOF) {
            failed = 1;
            break;
        }
    }
    if (!failed && pending_cr && fputc('\r', counter) == EOF) failed = 1;
    if (ferror(input)) failed = 1;
    if (fclose(input) == EOF) failed = 1;
    if (fflush(counter) == EOF) failed = 1;
    command_status = close_unix_command(counter);
    if (command_status != 0) {
        fprintf(stderr, "grep/wc failed. Check that Unix tools are installed.\n");
        failed = 1;
    }
    if (failed) {
        fprintf(stderr, "Could not count empty lines.\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
