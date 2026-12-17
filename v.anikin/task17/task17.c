#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>
#include <signal.h>

struct termios orig;

void restore_terminal() {
    tcsetattr(fileno(stdin), TCSANOW, &orig); 
}

int main(int argc, char* argv[]) {
    tcgetattr(fileno(stdin), &orig);
    atexit(restore_terminal);

    struct termios copy = orig;
    copy.c_lflag &= ~(ECHO | ICANON);
    copy.c_cc[VMIN] = 1;
    copy.c_cc[VTIME] = 0;
    tcsetattr(fileno(stdin), TCSANOW, &copy);
    
    char buff[41];
    int pos = 0;
    unsigned char ch;
    unsigned char erase = orig.c_cc[VERASE];
    unsigned char kill = orig.c_cc[VKILL];
    unsigned char werase = orig.c_cc[VWERASE];
    unsigned char eof = orig.c_cc[VEOF];

    while(read(fileno(stdin), &ch, 1) == 1) {
        if (ch == eof){
            if (pos == 0)
                break;
            else
                write(fileno(stdout), "\a", 1);
        }

        else if (ch == erase) {
            if (pos > 0) {
                pos--;
                write(fileno(stdout), "\b \b", 3);
            }
        }

        else if (ch == kill) {
            while (pos > 0){
                pos--;
                write(fileno(stdout), "\b \b", 3);
            }
        }

        else if (ch == werase) {
            while (pos > 0 && buff[pos - 1] == ' ') {
                pos--;
                write(fileno(stdout), "\b \b", 3);
            }
            while (pos > 0 && buff[pos - 1] != ' ') {
                pos--;
                write(fileno(stdout), "\b \b", 3);
            }
        }

        else if (ch == '\n') {
            write(fileno(stdout), "\n", 1);
            pos = 0;
        }

        else if (isprint(ch)) {

            if (pos < 40) {
                buff[pos++] = ch;
                write(fileno(stdout), &ch, 1);
            } 

            else { // pos == 40
                if (ch == ' ') {
                    write(fileno(stdout), "\n", 1);
                    pos = 0;
                } 

                else { // if ch != ' '
                    int word_start = 40;
                    while (word_start > 0 && buff[word_start - 1] != ' ')
                        word_start--;

                    if (word_start == 0 || word_start == 40) {
                        write(fileno(stdout), "\n", 1);
                        buff[0] = ch;
                        pos = 1;
                        write(fileno(stdout), &ch, 1);
                    } 
                    
                    else {
                        int word_len = 40 - word_start;
                        for (int i = 0; i < word_len; i++) {
                            write(fileno(stdout), "\b \b", 3);
                        }
                        write(fileno(stdout), "\n", 1);

                        memmove(buff, &buff[word_start], word_len);
                        buff[word_len] = ch;
                        pos = word_len + 1;
                        write(fileno(stdout), buff, pos);
                    }
                }
            }
        }

        else {
            write(fileno(stdout), "\a", 1);
        }
    }
    
    return 0;
}
