#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t beeps = 0;
static volatile sig_atomic_t quit_requested = 0;

static void handle_sigint(int sig) {
  (void)sig;
  if (write(STDOUT_FILENO, "\a", 1) == 1) {
    beeps++;
  }
}

static void handle_sigquit(int sig) {
  (void)sig;
  quit_requested = 1;
}

int main(void) {
  struct sigaction sa_int;
  memset(&sa_int, 0, sizeof(sa_int));
  sa_int.sa_handler = handle_sigint;
  sigemptyset(&sa_int.sa_mask);

  if (sigaction(SIGINT, &sa_int, NULL) == -1) {
    perror("sigaction(SIGINT) failed");
    return EXIT_FAILURE;
  }

  struct sigaction sa_quit;
  memset(&sa_quit, 0, sizeof(sa_quit));
  sa_quit.sa_handler = handle_sigquit;
  sigemptyset(&sa_quit.sa_mask);

  if (sigaction(SIGQUIT, &sa_quit, NULL) == -1) {
    perror("sigaction(SIGQUIT) failed");
    return EXIT_FAILURE;
  }

  sigset_t mask, oldmask;
  sigemptyset(&mask);
  sigaddset(&mask, SIGINT);
  sigaddset(&mask, SIGQUIT);

  if (sigprocmask(SIG_BLOCK, &mask, &oldmask) == -1) {
    perror("sigprocmask failed");
    return EXIT_FAILURE;
  }

  while (!quit_requested) {
    sigsuspend(&oldmask);
  }

  sigprocmask(SIG_SETMASK, &oldmask, NULL);
  printf("\nbeeped %d times\n", (int)beeps);

  return EXIT_SUCCESS;
}
