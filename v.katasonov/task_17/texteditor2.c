#include <unistd.h>
#include <stdio.h>
#include <termios.h>
#include <ctype.h>

#define CTRL_D 4
#define CTRL_W 23
#define MAX_LINE 40

static int find_word_start(const char *line, int len) {
    int i = len;

    while (i > 0 && line[i - 1] == ' ')
        i--;

    while (i > 0 && line[i - 1] != ' ')
        i--;

    return i;
}

int main(void) {
    struct termios old_tio, new_tio;
    cc_t erase_char, kill_char;
    char c;
    char line[MAX_LINE + 1];
    int line_len = 0;
    int word_start = 0;
    int i;

    if (tcgetattr(STDIN_FILENO, &old_tio) != 0) {
        perror("tcgetattr");
        return 1;
    }

    erase_char = old_tio.c_cc[VERASE];
    kill_char = old_tio.c_cc[VKILL];

    new_tio = old_tio;
    new_tio.c_lflag &= ~(ICANON | ECHO);
    new_tio.c_cc[VMIN] = 1;
    new_tio.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &new_tio) != 0) {
        perror("tcsetattr");
        return 1;
    }

    printf("Вводите символы (нажмите Ctrl+D для выхода):\r\n");
    fflush(stdout);

    while (read(STDIN_FILENO, &c, 1) == 1) {

        if (c == CTRL_D) {
            if (line_len == 0)
                break;

            write(STDOUT_FILENO, "\a", 1);
            continue;
        }

        if ((cc_t)c == erase_char) {
            if (line_len > 0) {
                write(STDOUT_FILENO, "\b \b", 3);
                line_len--;
                word_start = find_word_start(line, line_len);
            }
            continue;
        }

        if ((cc_t)c == kill_char) {
            while (line_len > 0) {
                write(STDOUT_FILENO, "\b \b", 3);
                line_len--;
            }
            word_start = 0;
            continue;
        }

        if (c == CTRL_W) {
            while (line_len > 0 && line[line_len - 1] == ' ') {
                write(STDOUT_FILENO, "\b \b", 3);
                line_len--;
            }

            while (line_len > 0 && line[line_len - 1] != ' ') {
                write(STDOUT_FILENO, "\b \b", 3);
                line_len--;
            }

            word_start = find_word_start(line, line_len);
            continue;
        }

        if (c == '\x1b') {
            int next1 = getchar();
            if (next1 == '[') {
                int next2 = getchar(); // 'A', 'B', 'C', or 'D'
                    write(STDOUT_FILENO, "\a", 1);
                }
        }   
        else if (isprint(c)) {
            if (c == ' ') {
                if (line_len == MAX_LINE) {
                    write(STDOUT_FILENO, "\r\n", 2);
                    line_len = 0;
                    word_start = 0;
                }

                line[line_len++] = c;
                write(STDOUT_FILENO, &c, 1);
                word_start = line_len;
            } else {
                if (line_len == MAX_LINE) {
                    if (word_start > 0) {
                        int ws = word_start;
                        int wlen = line_len - ws;

                        for (i = 0; i < wlen; i++)
                            write(STDOUT_FILENO, "\b \b", 3);

                        write(STDOUT_FILENO, "\r\n", 2);

                        for (i = 0; i < wlen; i++) {
                            line[i] = line[ws + i];
                            write(STDOUT_FILENO, &line[i], 1);
                        }

                        line_len = wlen;
                        word_start = 0;

                        line[line_len++] = c;
                        write(STDOUT_FILENO, &c, 1);
                    } else {
                        write(STDOUT_FILENO, "\r\n", 2);
                        line_len = 0;
                        word_start = 0;

                        line[line_len++] = c;
                        write(STDOUT_FILENO, &c, 1);
                    }
                } else {
                    if (line_len == 0 || line[line_len - 1] == ' ')
                        word_start = line_len;

                    line[line_len++] = c;
                    write(STDOUT_FILENO, &c, 1);
                }
            }
        } else {
            write(STDOUT_FILENO, "\a", 1);
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
    return 0;
}