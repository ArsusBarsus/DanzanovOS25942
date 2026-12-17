/* Task 28. Generate 100 numbers, sort externally, print ten per line. */
#include "process_compat.h"
#include <time.h>
#include <limits.h>

#define NUMBER_COUNT 100

int main(int argc, char **argv)
{
    FILE *sorter;
    unsigned int seed = (unsigned int)time(NULL);
    int i, failed = 0, command_status;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [seed]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 2) {
        char *end;
        unsigned long value;
        errno = 0;
        value = strtoul(argv[1], &end, 10);
        if (*argv[1] < '0' || *argv[1] > '9' || *end != '\0' ||
            errno == ERANGE || value > UINT_MAX) {
            fprintf(stderr, "Seed must be an unsigned integer.\n");
            return EXIT_FAILURE;
        }
        seed = (unsigned int)value;
    }

    srand(seed);
    /* sort -n compares numbers, not strings. xargs groups ten numbers
     * per output line. Both commands are standard Unix utilities.
     */
    sorter = open_unix_command(
        "command -v sort >/dev/null && command -v xargs >/dev/null && "
        "LC_ALL=C sort -n | xargs -n 10");
    if (sorter == NULL) {
        perror("popen");
        return EXIT_FAILURE;
    }
    for (i = 0; i < NUMBER_COUNT; ++i) {
        int number = rand() % 100;
        if (fprintf(sorter, "%d\n", number) < 0) {
            failed = 1;
            break;
        }
    }
    if (fflush(sorter) == EOF) failed = 1;
    /* Closing the pipe sends EOF to sort; pclose waits for the output. */
    command_status = close_unix_command(sorter);
    if (command_status != 0) {
        fprintf(stderr, "sort/xargs failed. Check that Unix tools are installed.\n");
        failed = 1;
    }
    if (failed) {
        fprintf(stderr, "Could not generate the sorted list.\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
