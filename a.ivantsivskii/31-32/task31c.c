#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

int main(int argc, char **argv) {
    int s;
    int i;
    int k;
    int count;
    struct sockaddr_un addr;
    FILE *f;

    if (argc < 4) {
        return 1;
    }

    if (strlen(argv[1]) >= sizeof addr.sun_path) {
        return 1;
    }

    s = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s == -1) {
        return 1;
    }

    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, argv[1], sizeof addr.sun_path - 1);

    if (connect(s, (struct sockaddr *)&addr, sizeof addr) == -1) {
        close(s);
        return 1;
    }

    f = fdopen(s, "w");
    count = atoi(argv[2]);

    for (k = 1; k <= count; k++) {
        for (i = 3; i < argc; i++) {
            fprintf(f, "%s%s", i > 3 ? " " : "", argv[i]);
        }
        fprintf(f, " %d\n", k);
        fflush(f);
    }

    fclose(f);

    return 0;
}