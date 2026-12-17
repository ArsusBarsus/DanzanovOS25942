#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
  const char *filename = (argc > 1) ? argv[1] : "file";
  pid_t pid = fork();

  if (pid < 0) {
    perror("fork failed");
    return EXIT_FAILURE;
  } else if (pid == 0) {
    printf("\n---- CHILD WAS BORN!\n");
    fflush(stdout);

    execlp("cat", "cat", filename, (char *)NULL);
    perror("execlp failed");
    _exit(EXIT_FAILURE);
  } else {
    printf("I dont pay child support\n");

    int status; // siginfo_t info;
    if (waitpid(pid, &status, 0) == -1) { // wait(&status) or waitid(P_PID, pid, &info, WEXITED);
      perror("waitpid failed");
      return EXIT_FAILURE;
    }

    printf("Cause i dont have kids\n");
  }

  return EXIT_SUCCESS;
}