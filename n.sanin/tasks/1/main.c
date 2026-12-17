#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/resource.h>

extern char **environ;

struct optrec {
    int opt;
    char *arg;
};

int main(int argc, char **argv) {
    struct optrec opts[argc];
    int n = 0;
    int c;

    while ((c = getopt(argc, argv, "ispuU:cC:dvV:")) != -1) {
        if (c == '?') {
            fprintf(stderr,
                    "Usage: %s [-i] [-s] [-p] [-u] [-Unew_ulimit] "
                    "[-c] [-Csize] [-d] [-v] [-Vname=value] ...\n",
                    argv[0]);
            return 1;
        }
        opts[n].opt = c;
        opts[n].arg = optarg;
        n++;
    }

    /* Обрабатываем справа налево */
    for (int i = n - 1; i >= 0; i--) {
        c = opts[i].opt;
        char *arg = opts[i].arg;

        switch (c) {
        case 'i':
            printf("real uid=%ld, effective uid=%ld, real gid=%ld, effective gid=%ld\n",
                   (long)getuid(), (long)geteuid(),
                   (long)getgid(), (long)getegid());
            break;

        case 's':
            if (setpgid(0, 0) == -1)
                perror("setpgid");
            else
                printf("process is group leader, pgid=%ld\n", (long)getpgrp());
            break;

        case 'p':
            printf("pid=%ld, ppid=%ld, pgid=%ld\n",
                   (long)getpid(), (long)getppid(), (long)getpgrp());
            break;

        case 'u': {
            struct rlimit rl;
            if (getrlimit(RLIMIT_FSIZE, &rl) == 0)
                printf("ulimit (RLIMIT_FSIZE) current=%lld\n",
                       (long long)rl.rlim_cur);
            else
                perror("getrlimit RLIMIT_FSIZE");
            break;
        }

        case 'U': {
            struct rlimit rl;
            long v = atol(arg);
            if (v < 0) {
                fprintf(stderr, "Invalid ulimit: %s\n", arg);
                break;
            }
            if (getrlimit(RLIMIT_FSIZE, &rl) == -1) {
                perror("getrlimit RLIMIT_FSIZE");
                break;
            }
            rl.rlim_cur = (rlim_t)v;
            if (setrlimit(RLIMIT_FSIZE, &rl) == -1)
                perror("setrlimit RLIMIT_FSIZE");
            else
                printf("ulimit changed to %ld\n", v);
            break;
        }

        case 'c': {
            struct rlimit rl;
            if (getrlimit(RLIMIT_CORE, &rl) == 0)
                printf("core size bytes=%lld\n", (long long)rl.rlim_cur);
            else
                perror("getrlimit RLIMIT_CORE");
            break;
        }

        case 'C': {
            struct rlimit rl;
            long v = atol(arg);
            if (v < 0) {
                fprintf(stderr, "Invalid core size: %s\n", arg);
                break;
            }
            if (getrlimit(RLIMIT_CORE, &rl) == -1) {
                perror("getrlimit RLIMIT_CORE");
                break;
            }
            rl.rlim_cur = (rlim_t)v;
            if (setrlimit(RLIMIT_CORE, &rl) == -1)
                perror("setrlimit RLIMIT_CORE");
            else
                printf("core size changed to %ld\n", v);
            break;
        }

        case 'd': {
            char buf[4096];
            if (getcwd(buf, sizeof buf) != NULL)
                printf("cwd=%s\n", buf);
            else
                perror("getcwd");
            break;
        }

        case 'v':
            for (char **ep = environ; *ep != NULL; ep++)
                printf("%s\n", *ep);
            break;

        case 'V': {
            char *eq = strchr(arg, '=');
            if (!eq) {
                fprintf(stderr, "-V requires name=value\n");
                break;
            }
            *eq = '\0';
            if (setenv(arg, eq + 1, 1) == -1)
                perror("setenv");
            else
                printf("set %s=%s\n", arg, eq + 1);
            *eq = '=';
            break;
        }
        }
    }

    return 0;
}
