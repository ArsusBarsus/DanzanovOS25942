#define _XOPEN_SOURCE 600

#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    int fd;
    int p[2];
    pid_t pid;
    char buf[4096];
    ssize_t n;
    ssize_t w;
    size_t i;
    size_t off;

    if (argc != 2) {
        return 1;
    }

    fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        return 1;
    }

    if (pipe(p) == -1) {
        close(fd);
        return 1;
    }

    pid = fork();
    if (pid == -1) {
        close(fd);
        close(p[0]);
        close(p[1]);
        return 1;
    }

    if (pid == 0) {
        close(p[1]);
        close(fd);

        while ((n = read(p[0], buf, sizeof buf)) > 0) {
            for (i = 0; i < (size_t)n; i++) {
                buf[i] = (char)toupper((unsigned char)buf[i]);
            }

            off = 0;
            while (off < (size_t)n) {
                w = write(STDOUT_FILENO, buf + off, (size_t)n - off);
                if (w <= 0) {
                    break;
                }
                off += (size_t)w;
            }
        }

        close(p[0]);
        _exit(0);
    }

    close(p[0]);

    while ((n = read(fd, buf, sizeof buf)) > 0) {
        off = 0;
        while (off < (size_t)n) {
            w = write(p[1], buf + off, (size_t)n - off);
            if (w <= 0) {
                break;
            }
            off += (size_t)w;
        }
    }

    close(fd);
    close(p[1]);

    if (waitpid(pid, NULL, 0) == -1) {
        return 1;
    }

    return 0;
}