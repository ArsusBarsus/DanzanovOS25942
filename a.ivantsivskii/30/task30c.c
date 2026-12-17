#define _XOPEN_SOURCE 600

#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

int main(int argc, char **argv) {
    int fd;
    int s;
    struct sockaddr_un addr;
    char buf[4096];
    ssize_t n;
    ssize_t w;
    size_t off;

    if (argc != 3) {
        return 1;
    }

    if (strlen(argv[1]) >= sizeof addr.sun_path) {
        return 1;
    }

    fd = open(argv[2], O_RDONLY);
    if (fd == -1) {
        return 1;
    }

    s = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s == -1) {
        close(fd);
        return 1;
    }

    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, argv[1], sizeof addr.sun_path - 1);

    if (connect(s, (struct sockaddr *)&addr, sizeof addr) == -1) {
        close(fd);
        close(s);
        return 1;
    }

    while ((n = read(fd, buf, sizeof buf)) > 0) {
        off = 0;
        while (off < (size_t)n) {
            w = write(s, buf + off, (size_t)n - off);
            if (w <= 0) {
                break;
            }
            off += (size_t)w;
        }
    }

    close(fd);
    close(s);

    return 0;
}