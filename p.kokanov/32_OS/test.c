#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s <char> <count>\n", argv[0]);
    return 1;
  }
  char ch = argv[1][0];
  int count = atoi(argv[2]);

  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  struct sockaddr_un a = { AF_UNIX, "sock" };
  if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) {
    perror("connect");
    return 1;
  }
  for (int i = 0; i < count; ++i) {
    char msg[1] = { ch };

    if (write(s, msg, 1) != 1) {
      perror("write");
      break;
    }
  }

  shutdown(s, SHUT_WR);
  close(s);
  return 0;
}
