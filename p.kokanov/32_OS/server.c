#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <poll.h>
#include <fcntl.h>
#include <signal.h>

#ifdef __sun
  #include <stropts.h>
  #define ASYNC_SIGNAL SIGPOLL
#else
  #define ASYNC_SIGNAL SIGIO
#endif

#define PATH "sock"
#define BUFFER_SIZE 4096
#define MAX_CLIENTS 128


static volatile sig_atomic_t got_signal = 0;

static void on_sigpoll(int sig) {
  (void)sig;
  got_signal = 1;
}

int main() {
  unlink(PATH);

  int fd = socket(AF_UNIX, SOCK_STREAM, 0);
  struct sockaddr_un addr = {AF_UNIX, PATH};

  bind(fd, (struct sockaddr *)&addr, sizeof(addr));
  listen(fd, 16);

  int flags = fcntl(fd, F_GETFL, 0);
#ifdef __sun
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    fcntl(fd, F_SETOWN, getpid());
    ioctl(fd, I_SETSIG, S_RDNORM | S_HANGUP | S_ERROR);
#else
    fcntl(fd, F_SETFL, flags | O_NONBLOCK | O_ASYNC);
    fcntl(fd, F_SETOWN, getpid());
#endif

  struct sigaction sa = {0};
  sa.sa_handler = on_sigpoll;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(ASYNC_SIGNAL, &sa, NULL);

  int fds[MAX_CLIENTS];
  int nfds = 0;

  while (1) {
    if (!got_signal) pause();

    if (!got_signal) continue;
    got_signal = 0;

    int client;
    while ((client = accept(fd, NULL, NULL)) >= 0) {
      if (nfds < MAX_CLIENTS) {
        int flags = fcntl(client, F_GETFL, 0);
#ifdef __sun
        fcntl(client, F_SETFL, flags | O_NONBLOCK);
        fcntl(client, F_SETOWN, getpid());
        ioctl(client, I_SETSIG, S_RDNORM | S_HANGUP | S_ERROR);
#else
        fcntl(client, F_SETFL, flags | O_NONBLOCK | O_ASYNC);
        fcntl(client, F_SETOWN, getpid());
#endif

        fds[nfds++] = client;
      } else {
        close(client);
      }
    }

    for (int i = 0; i < nfds; ++i) {
      char buf[BUFFER_SIZE + 1];
      size_t bytes = read(fds[i], buf, sizeof(buf) - 1);

      if (bytes > 0) {
        for (size_t l = 0; l < bytes; ++l) {
          buf[l] = toupper((unsigned char)buf[l]);
        }

        buf[bytes] = '\0';

        printf("%s", buf);
        fflush(stdout);
      } else {
        close(fds[i]);
        fds[i] = fds[--nfds];
        i--;
      }
    }
  }


  close(fd);
  unlink(PATH);

  return EXIT_SUCCESS;
}

