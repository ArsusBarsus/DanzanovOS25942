#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int write_all(int fd, const char *buf, size_t len) {
  size_t total = 0;
  while (total < len) {
    ssize_t n = write(fd, buf + total, len - total);
    if (n == -1) {
      if (errno == EINTR) {
        continue;
      }
      return -1;
    }
    total += (size_t)n;
  }
  return 0;
}

int main(void) {
  int fd[2];
  if (pipe(fd) == -1) {
    perror("pipe failed");
    return EXIT_FAILURE;
  }

  pid_t pid = fork();

  if (pid < 0) {
    perror("fork failed");
    close(fd[0]);
    close(fd[1]);
    return EXIT_FAILURE;
  } else if (pid == 0) {
    close(fd[0]);

    const char *text =
        "I'm at a bootloader Tryna choose, hold up Which Linux distro should I "
        "boot into? Half are too painful Half are just shameful Don't even "
        "think about Gentoo Though non-proprietary software does exist I can't "
        "last one minute without a driver fix Was windows really that much "
        "worse than this? Should I rm -rf and call it quits?\n";

    if (write_all(fd[1], text, strlen(text)) == -1) {
      perror("write to pipe failed");
      close(fd[1]);
      _exit(EXIT_FAILURE);
    }

    close(fd[1]);
    _exit(EXIT_SUCCESS);
  } else {
    close(fd[1]);

    char buffer[4096];
    ssize_t bytes_read;

    while ((bytes_read = read(fd[0], buffer, sizeof(buffer))) != 0) {
      if (bytes_read == -1) {
        if (errno == EINTR) {
          continue;
        }
        perror("read from pipe failed");
        close(fd[0]);
        waitpid(pid, NULL, 0);
        return EXIT_FAILURE;
      }

      for (ssize_t i = 0; i < bytes_read; ++i) {
        buffer[i] = (char)toupper((unsigned char)buffer[i]);
      }

      if (write_all(STDOUT_FILENO, buffer, (size_t)bytes_read) == -1) {
        perror("write to stdout failed");
        close(fd[0]);
        waitpid(pid, NULL, 0);
        return EXIT_FAILURE;
      }
    }

    close(fd[0]);

    int status;
    if (waitpid(pid, &status, 0) == -1) {
      perror("waitpid failed");
      return EXIT_FAILURE;
    }

    if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
      return EXIT_FAILURE;
    }
  }

  return EXIT_SUCCESS;
}
