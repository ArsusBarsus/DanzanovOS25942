#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <termios.h>

#define LINE_MAX 40

static struct termios saved;
static int changed;
static char line[LINE_MAX];
static int len;

static void restore_tty(void) {
    if (changed)
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved);
}

static void on_signal(int sig) {
    (void)sig;
    restore_tty();
    exit(1);
}

static void erase_chars(int n) {
    while (n-- > 0)
        write(STDOUT_FILENO, "\b \b", 3);
}

static void put_char(char c) {
    int i, w;

    if (len == LINE_MAX) {
        if (c == ' ') {
            write(STDOUT_FILENO, "\r\n", 2);
            len = 0;
            return;
        }
        i = len;
        while (i > 0 && line[i - 1] != ' ') {
            i--;
        }
            
        if (i > 0) {
            erase_chars(len - i);
            write(STDOUT_FILENO, "\r\n", 2);
            for (w = 0; i + w < len; w++)
                line[w] = line[i + w];
            len = w;
            write(STDOUT_FILENO, line, len);
        } else {
            write(STDOUT_FILENO, "\r\n", 2);
            len = 0;
        }
    }
    line[len++] = c;
    write(STDOUT_FILENO, &c, 1);
}

int main() {
    struct termios tty;
    unsigned char c;
    int erase, kill, werase, eof;
    int i;
    ssize_t n;

    if (tcgetattr(STDIN_FILENO, &saved) == -1) {
        perror("tcgetattr");
        return 1;
    }
    erase = saved.c_cc[VERASE];
    kill = saved.c_cc[VKILL];
    werase = saved.c_cc[VWERASE];
    eof = saved.c_cc[VEOF];

    tty = saved;
    tty.c_lflag &= ~(ICANON | ECHO | ISIG);
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &tty) == -1) {
        perror("tcsetattr");
        return 1;
    }
    changed = 1;
    atexit(restore_tty);
    signal(SIGINT, on_signal);
    signal(SIGHUP, on_signal);
    signal(SIGTERM, on_signal);

    write(STDOUT_FILENO, "\r\n", 2);

    while(1) {
        n = read(STDIN_FILENO, &c, 1);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            perror("read");
            break;
        }
        if (n == 0)
            break;
        if (c == eof) {
            if (len == 0)
                break;
        } else if (c == erase) {
            if (len > 0) {
                len--;
                erase_chars(1);
            }
        } else if (c == kill) {
            erase_chars(len);
            len = 0;
        } else if (c == werase) {
            i = len;
            while (i > 0 && line[i - 1] == ' ')
                i--;
            while (i > 0 && line[i - 1] != ' ')
                i--;
            erase_chars(len - i);
            len = i;
        } else if (c == '\n' || c == '\r') {
            write(STDOUT_FILENO, "\r\n", 2);
            len = 0;
        } else if (c >= ' ' && c <= '~') {
            put_char((char)c);
        } else {
            write(STDOUT_FILENO, "\a", 1);
        }
    }

    write(STDOUT_FILENO, "\r\n", 2);
    restore_tty();
    return 0;
}

