#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>

#define MAX_LEN 40

void ring_bell(void) {
    putchar('\a'); // CTRL-G
    fflush(stdout);
}

int main(void) {
    char line[MAX_LEN + 1];
    int len = 0;

    struct termios old_term, new_term;
    tcgetattr(STDIN_FILENO, &old_term);
    new_term = old_term;

    new_term.c_lflag &= ~(ICANON | ECHO);
    new_term.c_cc[VMIN] = 1;
    new_term.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &new_term);

    printf("CTRL-D exit program\n");

    char ch;
    while (1) {
        if (read(STDIN_FILENO, &ch, 1) != 1) break;

        if (ch == 27) { // ESC
            ring_bell();
            new_term.c_cc[VMIN] = 0;
            new_term.c_cc[VTIME] = 0;
            tcsetattr(STDIN_FILENO, TCSANOW, &new_term);

            char seq;
            while (read(STDIN_FILENO, &seq, 1) > 0) {}
            new_term.c_cc[VMIN] = 1;
            tcsetattr(STDIN_FILENO, TCSANOW, &new_term);
            continue;
        }

        if (ch == 4) {
            if (len == 0) {
                break;
            } else {
                ring_bell();
                continue;
            }
        }

        if (ch == old_term.c_cc[VERASE] || ch == 127 || ch == 8) {
            if (len > 0) {
                len--;
                printf("\b \b");
                fflush(stdout);
            } else {
                ring_bell();
            }
            continue;
        }

        if (ch == old_term.c_cc[VKILL]) {
            if (len > 0) {
                while (len > 0) {
                    len--;
                    printf("\b \b");
                }
                fflush(stdout);
            } else {
                ring_bell();
            }
            continue;
        }

        if (ch == 23) {
            if (len > 0) {
                while (len > 0 && line[len - 1] == ' ') {
                    len--;
                    printf("\b \b");
                }
                while (len > 0 && line[len - 1] != ' ') {
                    len--;
                    printf("\b \b");
                }
                fflush(stdout);
            } else {
                ring_bell();
            }
            continue;
        }

        if (ch == '\n') {
            putchar('\n');
            fflush(stdout);
            len = 0;
            continue;
        }

        if (!isprint((unsigned char)ch)) {
            ring_bell();
            continue;
        }

        if (len == MAX_LEN) {
            if (ch == ' ') {
                putchar('\n');
                len = 0;
            } else {
                int word_start = len;
                while (word_start > 0 && line[word_start - 1] != ' ') {
                    word_start--;
                }

                if (word_start > 0) {
                    int word_len = len - word_start;
                    for (int i = 0; i < word_len; i++) {
                        printf("\b \b");
                    }
                    putchar('\n');

                    memmove(line, line + word_start, word_len);
                    len = word_len;
                    for (int i = 0; i < len; i++) {
                        putchar(line[i]);
                    }
                    line[len++] = ch;
                    putchar(ch);
                } else {
                    putchar('\n');
                    len = 0;
                    line[len++] = ch;
                    putchar(ch);
                }
            }
            fflush(stdout);
            continue;
        }

        line[len++] = ch;
        putchar(ch);
        fflush(stdout);
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &old_term);

    return 0;
}
