#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <limits.h>
#include <sys/types.h>

#define MAX_LINES 1024
#define MAX_LINE_LEN 1024

static int global_fd = -1;

void alarm_handler(int sig) {
    (void)sig;
    char buf[1024];
    ssize_t n;

    write(STDOUT_FILENO, "\nTime is out! Full file content:\n", 33);

    if (global_fd != -1 && lseek(global_fd, 0, SEEK_SET) != -1) {
        while ((n = read(global_fd, buf, sizeof(buf))) > 0) {
            write(STDOUT_FILENO, buf, n);
        }
        close(global_fd);
    }
    _exit(0);
}

int parse_line_number(const char *str, int *out_num) {
    char *endptr;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    if (endptr == str) {
        return 0;
    }
    while (*endptr == ' ' || *endptr == '\t' || *endptr == '\n' || *endptr == '\r') {
        endptr++;
    }
    if (*endptr != '\0') {
        return 0;
    }
    if (errno == ERANGE || val < INT_MIN || val > INT_MAX) {
        return 0;
    }

    *out_num = (int)val;
    return 1;
}

int main(int argc, char *argv[]) {
    const char *filename = (argc > 1) ? argv[1] : "text.txt";

    global_fd = open(filename, O_RDONLY);
    if (global_fd == -1) {
        perror("open");
        return 1;
    }

    off_t offsets[MAX_LINES];
    size_t lengths[MAX_LINES];
    int line_count = 0;

    char ch;
    off_t current_start = 0;
    size_t current_len = 0;
    ssize_t bytes_read;

    while ((bytes_read = read(global_fd, &ch, 1)) > 0) {
        if (ch == '\n') {
            if (line_count >= MAX_LINES) {
                fprintf(stderr, "Too many lines in file\n");
                break;
            }
            offsets[line_count] = current_start;
            lengths[line_count] = current_len;
            line_count++;

            current_start = lseek(global_fd, 0L, SEEK_CUR);
            current_len = 0;
        } else {
            current_len++;
        }
    }

    if (bytes_read == -1) {
        perror("read");
        close(global_fd);
        return 1;
    }

    if (current_len > 0 && line_count < MAX_LINES) {
        offsets[line_count] = current_start;
        lengths[line_count] = current_len;
        line_count++;
    }

    struct sigaction sa;
    sa.sa_handler = alarm_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGALRM, &sa, NULL) == -1) {
        perror("sigaction");
        close(global_fd);
        return 1;
    }

    char input[128];
    char buf[MAX_LINE_LEN];
    int line_num;
    unsigned int timeout = 5; /* Первый таймаут — 5 секунд */

    while (1) {
        printf("\nEnter line number within %u seconds (0 to exit): ", timeout);
        fflush(stdout);

        alarm(timeout);
        char *res = fgets(input, sizeof(input), stdin);
        alarm(0);

        if (res == NULL) {
            printf("\nEOF reached. Exiting.\n");
            break;
        }

        /* Пользователь проявил активность — продлеваем окно ожидания до 30 секунд */
        timeout = 30;

        if (!parse_line_number(input, &line_num)) {
            printf("Invalid input! Please enter a valid integer (0 to exit).\n");
            continue;
        }

        if (line_num == 0) {
            break;
        }

        if (line_num < 1 || line_num > line_count) {
            printf("Line number out of range (1..%d)\n", line_count);
            continue;
        }

        int idx = line_num - 1;
        if (lengths[idx] >= sizeof(buf)) {
            fprintf(stderr, "Line is too long for buffer\n");
            continue;
        }

        if (lseek(global_fd, offsets[idx], SEEK_SET) == -1) {
            perror("lseek");
            break;
        }

        ssize_t n = read(global_fd, buf, lengths[idx]);
        if (n == -1) {
            perror("read line");
            break;
        }
        buf[n] = '\0';

        printf("Line %d: %s\n", line_num, buf);
    }

    close(global_fd);
    return 0;
}
