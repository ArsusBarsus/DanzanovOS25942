#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <signal.h>
#include <string.h>

#define MAX_LINE 40
#define CTRL_D 0x04
#define CTRL_G '\a'
#define CTRL_W 0x17

static struct termios orig_termios;
static int termios_saved = 0;

void restore_terminal(void) {
    if (termios_saved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
    }
}

void handle_signal(int sig) {
    (void)sig;
    restore_terminal();
    _exit(1);
}

void erase_chars_on_screen(int count) {
    for (int i = 0; i < count; i++) {
        write(STDOUT_FILENO, "\b \b", 3);
    }
}

int main(void) {
    if (!isatty(STDIN_FILENO)) {
        fprintf(stderr, "Standard input is not a terminal\n");
        return 1;
    }

    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        perror("tcgetattr");
        return 1;
    }
    termios_saved = 1;
    atexit(restore_terminal);

    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    struct termios raw = orig_termios;
    /* Выключаем канонический режим и автоматическое эхо */
    raw.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == -1) {
        perror("tcsetattr");
        return 1;
    }

    cc_t erase_char = orig_termios.c_cc[VERASE];
    cc_t kill_char = orig_termios.c_cc[VKILL];

    char line[MAX_LINE + 1];
    int len = 0;
    unsigned char ch;

    while (read(STDIN_FILENO, &ch, 1) == 1) {
        /* 5. CTRL-D в начале строки завершает программу */
        if (ch == CTRL_D && len == 0) {
            write(STDOUT_FILENO, "\n", 1);
            break;
        }

        /* 2. ERASE: стираем последний символ в текущей строке */
        if (ch == erase_char || ch == 0x7F || ch == 0x08) {
            if (len > 0) {
                len--;
                erase_chars_on_screen(1);
            } else {
                write(STDOUT_FILENO, "\a", 1);
            }
            continue;
        }

        /* 3. KILL: стираем всю текущую строку */
        if (ch == kill_char) {
            if (len > 0) {
                erase_chars_on_screen(len);
                len = 0;
            }
            continue;
        }

        /* 4. CTRL-W: стираем последнее слово вместе с предшествующими пробелами */
        if (ch == CTRL_W) {
            int erased = 0;
            /* Сначала убираем хвостовые пробелы, если они есть */
            while (len > 0 && line[len - 1] == ' ') {
                len--;
                erased++;
            }
            /* Затем убираем символы самого слова */
            while (len > 0 && line[len - 1] != ' ') {
                len--;
                erased++;
            }
            erase_chars_on_screen(erased);
            continue;
        }

        /* Перевод строки (Enter) */
        if (ch == '\n' || ch == '\r') {
            write(STDOUT_FILENO, "\n", 1);
            len = 0;
            continue;
        }

        /* 6. Все остальные непечатаемые символы издают звуковой сигнал CTRL-G */
        if (!isprint(ch)) {
            char bell = CTRL_G;
            write(STDOUT_FILENO, &bell, 1);
            continue;
        }

        /* 1 и 7. Обработка печатного символа с контролем длины строки (40 символов) */
        if (len < MAX_LINE) {
            line[len++] = (char)ch;
            write(STDOUT_FILENO, &ch, 1);
        } else {
            /* Достигнут 40-й столбец */
            if (ch == ' ') {
                write(STDOUT_FILENO, "\n", 1);
                len = 0;
            } else {
                /* Ищем начало слова, пересекающего 40-й столбец */
                int word_start = len;
                while (word_start > 0 && line[word_start - 1] != ' ') {
                    word_start--;
                }

                if (word_start > 0) {
                    /* Слово не на всю строку: переносим его на следующую строку */
                    int word_len = len - word_start;
                    erase_chars_on_screen(word_len);
                    write(STDOUT_FILENO, "\n", 1);

                    memmove(line, &line[word_start], (size_t)word_len);
                    len = word_len;
                    line[len++] = (char)ch;
                    write(STDOUT_FILENO, line, (size_t)len);
                } else {
                    /* Одно длинное слово из 40+ символов без пробелов */
                    write(STDOUT_FILENO, "\n", 1);
                    len = 0;
                    line[len++] = (char)ch;
                    write(STDOUT_FILENO, &ch, 1);
                }
            }
        }
    }

    return 0;
}
