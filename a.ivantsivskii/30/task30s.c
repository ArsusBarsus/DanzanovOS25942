#define _XOPEN_SOURCE 600

#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

int main(int argc, char **argv) {
    int ls;
    int cs;
    struct sockaddr_un addr;
    char buf[4096];
    char last = 0;
    ssize_t n;
    ssize_t w;
    size_t i;
    size_t off;

    if (argc != 2) {
        return 1;
    }

    if (strlen(argv[1]) >= sizeof addr.sun_path) {
        return 1;
    }

    ls = socket(AF_UNIX, SOCK_STREAM, 0);
    if (ls == -1) {
        return 1;
    }

    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, argv[1], sizeof addr.sun_path - 1);

    unlink(argv[1]);

    if (bind(ls, (struct sockaddr *)&addr, sizeof addr) == -1) {
        close(ls);
        return 1;
    }

    if (listen(ls, 1) == -1) {
        close(ls);
        unlink(argv[1]);
        return 1;
    }

    cs = accept(ls, NULL, NULL);
    if (cs == -1) {
        close(ls);
        unlink(argv[1]);
        return 1;
    }

    while ((n = read(cs, buf, sizeof buf)) > 0) {
        for (i = 0; i < (size_t)n; i++) {
            buf[i] = (char)toupper((unsigned char)buf[i]);
        }
        last = buf[n - 1];
        off = 0;
        while (off < (size_t)n) {
            w = write(STDOUT_FILENO, buf + off, (size_t)n - off);
            if (w <= 0) {
                break;
            }
            off += (size_t)w;
        }
    }

        if (last != '\n') {
        write(STDOUT_FILENO, "\n", 1);
    }

    close(cs);
    close(ls);
    unlink(argv[1]);

    return 0;
}