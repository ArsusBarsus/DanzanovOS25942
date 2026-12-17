#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>

#define MAX_LEN 40
#define CTRL_D 4
#define CTRL_G 7
#define CTRL_W 23

struct termios orig_termios;

void restore_terminal(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void erase_chars_on_screen(int n) {
    for (int i = 0; i < n; i++) {
        write(STDOUT_FILENO, "\b \b", 3);
    }
}

int main(void) {
    struct termios raw;

    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        perror("tcgetattr");
        return 1;
    }

    
    atexit(restore_terminal);

    
    cc_t erase_char = orig_termios.c_cc[VERASE]; 
    cc_t kill_char  = orig_termios.c_cc[VKILL];  

    raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON); 
    raw.c_cc[VMIN] = 1;              
    raw.c_cc[VTIME] = 0;             

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        perror("tcsetattr");
        return 1;
    }

    char line[MAX_LEN + 1]; 
    int len = 0;            
    char c;

    while (read(STDIN_FILENO, &c, 1) == 1) {

        if (c == CTRL_D && len == 0) {
            write(STDOUT_FILENO, "\n", 1);
            break;
        }


        if ((cc_t)c == erase_char) {
            if (len > 0) {
                len--;
                erase_chars_on_screen(1);
            }
            continue;
        }


        if ((cc_t)c == kill_char) {
            if (len > 0) {
                erase_chars_on_screen(len);
                len = 0;
            }
            continue;
        }

        if (c == CTRL_W) {
            int erased = 0;
            while (len > 0 && line[len - 1] == ' ') {
                len--;
                erased++;
            }

            while (len > 0 && line[len - 1] != ' ') {
                len--;
                erased++;
            }
            erase_chars_on_screen(erased);
            continue;
        }

        
        if (c == '\n' || c == '\r') {
            write(STDOUT_FILENO, "\n", 1);
            len = 0;
            continue;
        }

        
        if (!isprint((unsigned char)c)) {
            char bell = CTRL_G;
            write(STDOUT_FILENO, &bell, 1);
            continue;
        }

        
        if (len < MAX_LEN) {
            
            line[len++] = c;
            write(STDOUT_FILENO, &c, 1);
        } else {
            
            if (c == ' ') {
                
                write(STDOUT_FILENO, "\n", 1);
                len = 0;
            } else {
            
                int word_start = len;
                while (word_start > 0 && line[word_start - 1] != ' ') {
                    word_start--;
                }

                if (word_start == 0) {
                    
                    
                    write(STDOUT_FILENO, "\n", 1);
                    line[0] = c;
                    len = 1;
                    write(STDOUT_FILENO, &c, 1);
                } else {
                    
                    int word_len = len - word_start;

                
                    erase_chars_on_screen(word_len);

                    
                    write(STDOUT_FILENO, "\n", 1);

                    
                    memmove(line, &line[word_start], word_len);
                    line[word_len] = c;
                    len = word_len + 1;

                    write(STDOUT_FILENO, line, len);
                }
            }
        }
    }

    return 0;
}

