#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <string.h>
#include <signal.h>

#define MAX_LINE 40
#define MAX_ROWS 128

static struct termios orig_tio;
static void restore_term(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_tio);
}
static char rows[MAX_ROWS][MAX_LINE + 2];
static int row_len[MAX_ROWS];
static int nrows = 1;

static void redraw(void) {
    write(STDOUT_FILENO, "\r", 1);
    for (int i = 0; i < nrows - 1; i++)
        write(STDOUT_FILENO, "\033[A", 3);
    write(STDOUT_FILENO, "\033[J", 3);
    for (int r = 0; r < nrows; r++) {
        if (r > 0)
            write(STDOUT_FILENO, "\n", 1);
        write(STDOUT_FILENO, rows[r], row_len[r]);
    }
}

static void add_char(char c) {
    int r = nrows - 1;
    if (row_len[r] < MAX_LINE) {
        rows[r][row_len[r]++] = c;
        rows[r][row_len[r]] = '\0';
        return;
    }
    if (c == ' ') {
        nrows++;
        row_len[nrows - 1] = 1;
        rows[nrows - 1][0] = c;
        rows[nrows - 1][1] = '\0';
        return;
    }

    int ws = row_len[r];
    while (ws > 0 && rows[r][ws - 1] != ' ') ws--;

    if (ws == 0) {
        nrows++;
        row_len[nrows - 1] = 1;
        rows[nrows - 1][0] = c;
        rows[nrows - 1][1] = '\0';
    } 
    else {
        int wlen = row_len[r] - ws;
        char word[MAX_LINE + 2];
        memcpy(word, rows[r] + ws, wlen);
        word[wlen] = '\0';
        row_len[r] = ws;
        rows[r][ws] = '\0';

        nrows++;
        memcpy(rows[nrows - 1], word, wlen);
        rows[nrows - 1][wlen] = c;
        row_len[nrows - 1] = wlen + 1;
        rows[nrows - 1][wlen + 1] = '\0';
    }
}

int main(void) {
    if (tcgetattr(STDIN_FILENO, &orig_tio) < 0) {
        perror("tcgetattr");
        return 1;
    }
    atexit(restore_term);

    struct termios tio = orig_tio;
    tio.c_lflag &= ~(ECHO | ICANON);
    tio.c_cc[VMIN] = 1;
    tio.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &tio) < 0) {
        perror("tcsetattr");
        return 1;
    }

    row_len[0] = 0;
    rows[0][0] = '\0';
    for (;;) {
        unsigned char c;
        if (read(STDIN_FILENO, &c, 1) != 1)
            break;

        if (c == 4) {                    // CTRL-D
            if (nrows == 1 && row_len[0] == 0)
                break;
            continue;
        }
        if (c == orig_tio.c_cc[VERASE]) { // ERASE
            int r = nrows - 1;
            if (row_len[r] > 0) {
                row_len[r]--;
                rows[r][row_len[r]] = '\0';
                if (row_len[r] == 0 && r > 0)
                    nrows--;
            }
            redraw();
            continue;
        }
        if (c == orig_tio.c_cc[VKILL]) {  // KILL
            nrows = 1;
            row_len[0] = 0;
            rows[0][0] = '\0';
            redraw();
            continue;
        }
        if (c == 23) {                    // CTRL-W
            int r = nrows - 1;
            while (r >= 0 && row_len[r] == 0) r--;
            if (r < 0) continue;

            while (row_len[r] > 0 && rows[r][row_len[r] - 1] == ' ') {
                row_len[r]--;
                rows[r][row_len[r]] = '\0';
                if (row_len[r] == 0 && r > 0) { nrows--; r--; }
            }
            while (r >= 0 && row_len[r] > 0 && rows[r][row_len[r] - 1] != ' ') {
                row_len[r]--;
                rows[r][row_len[r]] = '\0';
                if (row_len[r] == 0 && r > 0) { nrows--; r--; }
            }
            while (nrows > 1 && row_len[nrows - 1] == 0) nrows--;
            redraw();
            continue;
        }
        if (c < 32 || c > 126) { 
            write(STDOUT_FILENO, "\a", 1);
            continue;
        }

        add_char((char)c);
        redraw();
    }
    return 0;
}
