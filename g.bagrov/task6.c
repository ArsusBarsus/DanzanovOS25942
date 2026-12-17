/* Task 6: indexed text-file lines, with a five-second input deadline.
 * POSIX (OpenIndiana/Solaris/Linux): alarm + SIGALRM + pselect.
 * Windows: console input and GetTickCount; no POSIX alarm exists there.
 * Save this source as UTF-8. Input files: ordinary text, not UTF-16.
 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200112L
#define _FILE_OFFSET_BITS 64
#endif
#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
#define __USE_MINGW_ANSI_STDIO 1
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <fcntl.h>
#include <limits.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <conio.h>
typedef __int64 Offset;
#define file_read _read
#define file_seek _lseeki64
#define file_close _close
#else
#include <unistd.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/types.h>
typedef off_t Offset;
#define file_read read
#define file_seek lseek
#define file_close close
#endif

#define WAIT_SECONDS 5
#define BLOCK_SIZE 4096

typedef struct {
    Offset offset;
    Offset length;             /* Bytes, including the line ending if present. */
} Line;

enum InputResult { INPUT_ERROR = -1, INPUT_TIMEOUT, INPUT_OK,
                   INPUT_EOF, INPUT_TOO_LONG };

static int append_line(Line **lines, size_t *count, size_t *capacity,
                       Offset offset, Offset length)
{
    if (*count == *capacity) {
        size_t next = *capacity ? *capacity * 2 : 32;
        Line *replacement;
        if (next < *capacity || next > (size_t)-1 / sizeof **lines) {
            errno = ENOMEM;
            return -1;
        }
        replacement = (Line *)realloc(*lines, next * sizeof **lines);
        if (replacement == NULL) return -1;
        *lines = replacement;
        *capacity = next;
    }
    (*lines)[*count].offset = offset;
    (*lines)[*count].length = length;
    ++*count;
    return 0;
}

static int build_index(int fd, Line **lines, size_t *count, Offset *file_size)
{
    char block[BLOCK_SIZE];
    Offset start = 0;
    size_t capacity = 0;
    *lines = NULL;
    *count = 0;
    *file_size = 0;
    if (file_seek(fd, 0, SEEK_SET) == (Offset)-1) return -1;
    for (;;) {
        int n = (int)file_read(fd, block, sizeof block);
        Offset end, base;
        int i;
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) break;
        /* Equivalent to the assignment's lseek(fd, 0L, 1). */
        end = file_seek(fd, 0, SEEK_CUR);
        if (end == (Offset)-1) return -1;
        base = end - n;
        for (i = 0; i < n; ++i) {
            if (block[i] == '\n') {
                Offset after_newline = base + i + 1;
                if (append_line(lines, count, &capacity, start,
                                after_newline - start) < 0) return -1;
                start = after_newline;
            }
        }
        *file_size = end;
    }
    /* A final newline does not create an additional empty line. */
    if (start < *file_size)
        return append_line(lines, count, &capacity, start, *file_size - start);
    return 0;
}

static int print_range(int fd, Offset start, Offset length, int add_newline)
{
    char block[BLOCK_SIZE + 1];
    int last = '\n';
    if (file_seek(fd, start, SEEK_SET) == (Offset)-1) return -1;
    while (length > 0) {
        unsigned int wanted = length > BLOCK_SIZE ? BLOCK_SIZE :
                              (unsigned int)length;
        int n = (int)file_read(fd, block, wanted);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) { errno = EIO; return -1; }
        block[n] = '\0';
        if (printf("%s", block) < 0) return -1;
        last = (unsigned char)block[n - 1];
        length -= n;
    }
    if (add_newline && last != '\n' && printf("\n") < 0) return -1;
    return 0;
}

#ifndef _WIN32
static volatile sig_atomic_t expired = 0;

static void on_alarm(int signal_number)
{
    (void)signal_number;
    expired = 1;               /* No printf, allocation or file I/O here. */
}

static int initialize_input(void)
{
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = on_alarm;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;       /* In particular, do not set SA_RESTART. */
    return sigaction(SIGALRM, &action, NULL);
}

static int read_number_text(char *text, size_t capacity)
{
    sigset_t alarm_set, old_mask, wait_mask, pending;
    int flags, result = INPUT_ERROR, too_long = 0, saved_errno;
    size_t used = 0;
    sigemptyset(&alarm_set);
    sigaddset(&alarm_set, SIGALRM);
    if (sigprocmask(SIG_BLOCK, &alarm_set, &old_mask) < 0) return INPUT_ERROR;
    flags = fcntl(STDIN_FILENO, F_GETFL);
    if (flags < 0) {
        saved_errno = errno;
        sigprocmask(SIG_SETMASK, &old_mask, NULL);
        errno = saved_errno;
        return INPUT_ERROR;
    }
    if (fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK) < 0) {
        saved_errno = errno;
        sigprocmask(SIG_SETMASK, &old_mask, NULL);
        errno = saved_errno;
        return INPUT_ERROR;
    }
    expired = 0;
    wait_mask = old_mask;
    sigdelset(&wait_mask, SIGALRM);
    alarm(WAIT_SECONDS);
    for (;;) {
        fd_set input;
        int ready;
        char ch;
        ssize_t n;
        if (expired) { result = INPUT_TIMEOUT; break; }
        FD_ZERO(&input);
        FD_SET(STDIN_FILENO, &input);
        /* Atomically unblock SIGALRM while waiting: no check/read race. */
        ready = pselect(STDIN_FILENO + 1, &input, NULL, NULL, NULL, &wait_mask);
        if (ready < 0) {
            if (errno == EINTR) continue;
            break;
        }
        n = read(STDIN_FILENO, &ch, 1);
        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
                continue;
            break;
        }
        if (n == 0) {
            result = used || too_long ?
                     (too_long ? INPUT_TOO_LONG : INPUT_OK) : INPUT_EOF;
            break;
        }
        if (ch == '\n') {
            result = too_long ? INPUT_TOO_LONG : INPUT_OK;
            break;
        }
        if (used + 1 < capacity) text[used++] = ch;
        else too_long = 1;
    }
    saved_errno = errno;
    alarm(0);
    /* The timer may have expired while SIGALRM was blocked after pselect. */
    if (sigpending(&pending) == 0 && sigismember(&pending, SIGALRM))
        result = INPUT_TIMEOUT;
    if (expired) result = INPUT_TIMEOUT;
    text[used] = '\0';
    if (fcntl(STDIN_FILENO, F_SETFL, flags) < 0) {
        result = INPUT_ERROR;
        saved_errno = errno;
    }
    if (sigprocmask(SIG_SETMASK, &old_mask, NULL) < 0) {
        result = INPUT_ERROR;
        saved_errno = errno;
    }
    errno = saved_errno;
    return result;
}
#else
static int initialize_input(void) { return 0; }

static int read_number_text(char *text, size_t capacity)
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode, started = GetTickCount();
    int console = GetConsoleMode(input, &mode) != 0;
    size_t used = 0;
    int too_long = 0;
    for (;;) {
        int ch;
        if ((DWORD)(GetTickCount() - started) >= WAIT_SECONDS * 1000UL)
            return INPUT_TIMEOUT;
        if (console) {
            if (!_kbhit()) { Sleep(10); continue; }
            ch = _getch();
            if (ch == 0 || ch == 224) { (void)_getch(); continue; }
            if (ch == 26 || ch == 4) return INPUT_EOF;
            if (ch == '\b') {
                if (used > 0) { --used; printf("\b \b"); fflush(stdout); }
                continue;
            }
            if (ch == '\r') ch = '\n';
            printf("%c", ch);
            fflush(stdout);
        } else {
            char byte;
            int n;
            if (GetFileType(input) == FILE_TYPE_PIPE) {
                DWORD available;
                if (!PeekNamedPipe(input, NULL, 0, NULL, &available, NULL)) {
                    if (GetLastError() == ERROR_BROKEN_PIPE) {
                        text[used] = '\0';
                        return used || too_long ?
                            (too_long ? INPUT_TOO_LONG : INPUT_OK) : INPUT_EOF;
                    }
                    errno = EIO;
                    return INPUT_ERROR;
                }
                if (available == 0) { Sleep(10); continue; }
            }
            n = _read(0, &byte, 1);
            if (n < 0) return INPUT_ERROR;
            if (n == 0) {
                text[used] = '\0';
                return used || too_long ?
                    (too_long ? INPUT_TOO_LONG : INPUT_OK) : INPUT_EOF;
            }
            ch = (unsigned char)byte;
        }
        if (ch == '\n') {
            text[used] = '\0';
            return too_long ? INPUT_TOO_LONG : INPUT_OK;
        }
        if (used + 1 < capacity) text[used++] = (char)ch;
        else too_long = 1;
    }
}
#endif

int main(int argc, char **argv)
{
    int fd, status = EXIT_SUCCESS;
    Line *lines = NULL;
    size_t count = 0;
    Offset file_size;
    if (argc != 2) {
        fprintf(stderr, "Usage: %s text-file\n", argv[0]);
        return EXIT_FAILURE;
    }
#ifdef _WIN32
    fd = _open(argv[1], _O_RDONLY | _O_BINARY);
    /* Preserve CRLF bytes when printing the original file. */
    if (_setmode(_fileno(stdout), _O_BINARY) < 0) {
        perror("stdout");
        if (fd >= 0) file_close(fd);
        return EXIT_FAILURE;
    }
#else
    fd = open(argv[1], O_RDONLY);
#endif
    if (fd < 0) { perror("open"); return EXIT_FAILURE; }
    if (build_index(fd, &lines, &count, &file_size) < 0) {
        perror("build_index");
        status = EXIT_FAILURE;
        goto cleanup;
    }
    printf("Lines: %llu\n", (unsigned long long)count);
#ifdef PRINT_INDEX
    {
        size_t i;
        printf("Number  Offset  Length (bytes, including newline)\n");
        for (i = 0; i < count; ++i)
            printf("%llu  %lld  %lld\n", (unsigned long long)(i + 1),
                   (long long)lines[i].offset, (long long)lines[i].length);
    }
#endif
    if (count == 0) { printf("The file is empty.\n"); goto cleanup; }
    if (initialize_input() < 0) {
        perror("initialize_input");
        status = EXIT_FAILURE;
        goto cleanup;
    }
    for (;;) {
        char text[128], *end;
        long long number;
        int result;
        printf("Line number (1..%llu, 0 = exit), %d seconds: ",
               (unsigned long long)count, WAIT_SECONDS);
        if (fflush(stdout) == EOF) {
            status = EXIT_FAILURE;
            break;
        }
        result = read_number_text(text, sizeof text);
        if (result == INPUT_TIMEOUT) {
            printf("\nTime is up. Full file:\n");
            if (print_range(fd, 0, file_size, 0) < 0) {
                perror("print file");
                status = EXIT_FAILURE;
            }
            break;
        }
        if (result == INPUT_EOF) { printf("\n"); break; }
        if (result == INPUT_ERROR) {
            perror("input");
            status = EXIT_FAILURE;
            break;
        }
        if (result == INPUT_TOO_LONG) {
            printf("Input is too long.\n");
            continue;
        }
        errno = 0;
        number = strtoll(text, &end, 10);
        if (end == text || errno == ERANGE) {
            printf("Enter an integer.\n");
            continue;
        }
        while (isspace((unsigned char)*end)) ++end;
        if (*end != '\0') { printf("Enter an integer.\n"); continue; }
        if (number == 0) break;
        if (number < 1 || (unsigned long long)number > count) {
            printf("No such line.\n");
            continue;
        }
        if (print_range(fd, lines[number - 1].offset,
                        lines[number - 1].length, 1) < 0) {
            perror("print line");
            status = EXIT_FAILURE;
            break;
        }
    }
cleanup:
    free(lines);
    if (file_close(fd) < 0) { perror("close"); status = EXIT_FAILURE; }
    if (fflush(stdout) == EOF) status = EXIT_FAILURE;
    return status;
}
