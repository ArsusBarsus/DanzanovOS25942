#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static int write_all(int fd, const unsigned char *data, size_t length)
{
    while (length > 0) {
        ssize_t written = write(fd, data, length);
        if (written == -1) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (written == 0) {
            errno = EIO;
            return -1;
        }
        data += written;
        length -= (size_t)written;
    }
    return 0;
}

static int print_uppercase(int input)
{
    unsigned char buffer[4096];
    while (1) {
        ssize_t length = read(input, buffer, sizeof(buffer));
        if (length == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("read");
            return EXIT_FAILURE;
        }
        if (length == 0) {
            return EXIT_SUCCESS;
        }

        for (ssize_t i = 0; i < length; ++i) {
            buffer[i] = (unsigned char)toupper(buffer[i]);
        }
        if (write_all(STDOUT_FILENO, buffer, (size_t)length) == -1) {
            perror("write stdout");
            return EXIT_FAILURE;
        }
    }
}

int main(void)
{
    const unsigned char text[] = "Hello, World!\nMixEd CaSe.\n";

    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    int channel[2];
    if (pipe(channel) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        close(channel[0]);
        close(channel[1]);
        return EXIT_FAILURE;
    }
    if (child == 0) {
        close(channel[1]);
        int result = print_uppercase(channel[0]);
        close(channel[0]);
        _exit(result);
    }

    close(channel[0]);
    int result = EXIT_SUCCESS;
    if (write_all(channel[1], text, sizeof(text) - 1) == -1) {
        perror("write pipe");
        result = EXIT_FAILURE;
    }
    close(channel[1]);

    int status;
    pid_t finished;
    do {
        finished = waitpid(child, &status, 0);
    } while (finished == -1 && errno == EINTR);

    if (finished == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    return result;
}
