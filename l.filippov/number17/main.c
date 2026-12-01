#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>

#define MAX_LEN 40

int main(void) {
    char line[MAX_LEN + 1];
    int len = 0;


    struct termios old_term, new_term; // Save old settings
    tcgetattr(STDIN_FILENO, &old_term);
    new_term = old_term;

    new_term.c_lflag &= ~(ICANON | ECHO);
    new_term.c_cc[VMIN] = 1;
    new_term.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &new_term);

    printf("CTRL-D - stop program\n");


    char ch;

    while (1) {
        if (read(STDIN_FILENO, &ch, 1) != 1) break;
        if (ch == 4) {
            // CTRL-D
            if (len == 0)
                break;
            continue;
        }

        if (ch == old_term.c_cc[VERASE] || ch == 127 || ch == 8) {
            // Backspace
            if (len > 0) {
                len--;
                printf("\b \b");
                fflush(stdout);
            }
            continue;
        }

        if (ch == old_term.c_cc[VKILL]) {
            // KILL
            while (len > 0) {
                len--;
                printf("\b \b");
            }
            fflush(stdout);
            continue;
        }

        // CTRL-W: удаление последнего слова
        if (ch == 23) {
            while (len > 0 && line[len - 1] == ' ') {
                len--;
                printf("\b \b");
            }
            while (len > 0 && line[len - 1] != ' ') {
                len--;
                printf("\b \b");
            }

            fflush(stdout);
            continue;
        }

        if (!isprint((unsigned char)ch) && ch != '\n') {
            putchar('\a');
            fflush(stdout);
            continue;
        }

        // Enter
        if (ch == '\n') {
            putchar('\n');
            len = 0;
            continue;
        }

        if (len >= MAX_LEN) {
            putchar('\a');
            fflush(stdout);
            continue;
        }
        /*
                if (len == MAX_LEN - 1 && ch != ' ') {
                    int word_start = len;

                    while (word_start > 0 && line[word_start - 1] != ' ')
                        word_start--;

                    if (word_start > 0) {
                        int word_len = len - word_start + 1;

                        // Переносим слово, если оно не помещается
                        if (word_len > 1) {
                            printf("\n");
                            memmove(line, line + word_start, len - word_start);
                            len -= word_start;
                        }
                    }
                } */
        if (len == MAX_LEN-1) {
            printf("\n");
            len = 0;
        }

        // Добавляем и отображаем символ
        line[len++] = ch;
        putchar(ch);
        fflush(stdout);
    }

    // Восстанавливаем настройки терминала
    tcsetattr(STDIN_FILENO, TCSANOW, &old_term);

    printf("\nПрограмма завершена.\n");

    return 0;
}
