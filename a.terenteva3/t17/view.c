#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define MAX_LINE 40

static struct termios old_term;
static volatile sig_atomic_t term_configured = 0;

static void restore_terminal_on_signal(int sig) {
  if (term_configured) {
    tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
  }
  _exit(128 + sig);
}

static size_t tail_word_len(const char *line, size_t len) {
  size_t w = 0;
  while (w < len && !isspace((unsigned char)line[len - 1 - w])) {
    w++;
  }
  return w;
}

int main(void) {
  if (!isatty(STDIN_FILENO)) {
    fprintf(stderr, "Standard input is not a terminal\n");
    return EXIT_FAILURE;
  }

  if (tcgetattr(STDIN_FILENO, &old_term) != 0) {
    perror("tcgetattr failed");
    return EXIT_FAILURE;
  }

  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = restore_terminal_on_signal;
  sigemptyset(&sa.sa_mask);
  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);

  struct termios new_term = old_term;
  new_term.c_lflag &= ~(ICANON | ECHO);
  new_term.c_cc[VMIN] = 1;
  new_term.c_cc[VTIME] = 0;

  if (tcsetattr(STDIN_FILENO, TCSANOW, &new_term) != 0) {
    perror("tcsetattr failed");
    return EXIT_FAILURE;
  }
  term_configured = 1;

  cc_t erasec = old_term.c_cc[VERASE];
  cc_t killc = old_term.c_cc[VKILL];
  cc_t eofc = old_term.c_cc[VEOF];
#ifdef VWERASE
  cc_t werasec = old_term.c_cc[VWERASE];
#endif

  size_t len = 0;
  size_t word = 0;
  char line[MAX_LINE];
  setbuf(stdout, NULL);

  while (1) {
    int ch = getchar();

    if (ch == EOF) {
      break;
    }
    if (ch == '\r') {
      ch = '\n';
    }

    if (ch == '\x1b') {
      ch = getchar();
      if (ch == '[' || ch == 'O') {
        do {
          ch = getchar();
        } while (ch != EOF && (ch < 'a' || ch > 'z') &&
                 (ch < 'A' || ch > 'Z') && ch != '~');
      }
      putchar('\a');
      continue;
    }

    if (erasec != _POSIX_VDISABLE && ch == erasec) {
      if (len > 0) {
        fputs("\b \b", stdout);
        len--;
        word = tail_word_len(line, len);
      }
    } else if (killc != _POSIX_VDISABLE && ch == killc) {
      while (len > 0) {
        fputs("\b \b", stdout);
        len--;
      }
      word = 0;
    } else if (
#ifdef VWERASE
        (werasec != _POSIX_VDISABLE && ch == werasec) ||
#endif
        ch == '\x17') {
      size_t new_len = len;
      while (new_len > 0 && isspace((unsigned char)line[new_len - 1])) {
        new_len--;
      }
      while (new_len > 0 && !isspace((unsigned char)line[new_len - 1])) {
        new_len--;
      }
      while (len > new_len) {
        fputs("\b \b", stdout);
        len--;
      }
      word = tail_word_len(line, len);
    } else if ((eofc != _POSIX_VDISABLE && ch == eofc) || ch == '\x04') {
      if (len == 0) {
        break;
      }
      putchar('\a');
    } else if (ch == '\n') {
      putchar(ch);
      len = 0;
      word = 0;
    } else if (!isprint((unsigned char)ch)) {
      putchar('\a');
    } else if (len == MAX_LINE) {
      if (isspace((unsigned char)ch) || word == 0 || word >= MAX_LINE) {
        putchar('\n');
        len = 0;
        word = 0;
        if (!isspace((unsigned char)ch)) {
          line[len++] = (char)ch;
          putchar(ch);
          word = 1;
        }
      } else {
        for (size_t i = 0; i < word; ++i) {
          fputs("\b \b", stdout);
        }
        putchar('\n');
        memmove(line, line + len - word, word);
        for (size_t i = 0; i < word; ++i) {
          putchar((unsigned char)line[i]);
        }
        line[word] = (char)ch;
        putchar(ch);
        len = word + 1;
        word = len;
      }
    } else {
      line[len++] = (char)ch;
      putchar(ch);
      if (!isspace((unsigned char)ch)) {
        word++;
      } else {
        word = 0;
      }
    }
  }

  if (tcsetattr(STDIN_FILENO, TCSANOW, &old_term) != 0) {
    perror("tcsetattr failed");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
