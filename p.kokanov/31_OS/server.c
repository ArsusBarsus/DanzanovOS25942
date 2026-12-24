#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <poll.h>

#define PATH "sock"
#define BUFFER_SIZE 4096
#define MAX_CLIENTS 64

int main() {
  unlink(PATH);

  int fd = socket(AF_UNIX, SOCK_STREAM, 0);
  struct sockaddr_un addr = {AF_UNIX, PATH};

  bind(fd, (struct sockaddr *)&addr, sizeof(addr));
  listen(fd, 1);

  struct pollfd pfds[MAX_CLIENTS];
  int nfds = 1;
  pfds[0] = (struct pollfd){fd, POLLIN, 0};

  while (1) {
    poll(pfds, nfds, -1);

    if (pfds[0].revents & POLLIN) {
      int client = accept(fd, NULL, NULL);

      if (client >= 0 && nfds < MAX_CLIENTS) {
        pfds[nfds++] = (struct pollfd){client, POLLIN, 0};
      } else if (client >= 0) {
        close(client);
      }
    }

    for (int i = 1; i < nfds; ++i) {
      if(pfds[i].fd == -1) continue;
      if (!(pfds[i].revents & (POLLIN | POLLHUP | POLLERR))) continue;

      char buf[BUFFER_SIZE + 1];
      size_t bytes = read(pfds[i].fd, buf, sizeof(buf));

      if (bytes > 0) {
        for (size_t l = 0; l < bytes; ++l) {
          buf[l] = toupper((unsigned char)buf[l]);
        }

        buf[bytes] = '\0';

        printf("%s", buf);
        fflush(stdout);
      } else {
        close(pfds[i].fd);
        pfds[i] = pfds[--nfds];
        i--;
      }
    }
  }


  close(fd);
  unlink(PATH);

  return EXIT_SUCCESS;
}

