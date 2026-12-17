#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <libgen.h>

int main(int argc, char **argv) {
    int i;
    struct stat st;
    struct passwd *pw;
    struct group *gr;
    struct tm *tm;
    mode_t m;
    char perms[11];
    char sizebuf[32];
    char own[64];
    char grp[64];
    char date[32];
    char *name;

    if (argc < 2) {
        return 1;
    }

    printf("%-10s %4s %-8s %-8s %8s %16s %s\n", "MODE", "LINK", "OWNER", "GROUP", "SIZE", "MODIFIED", "NAME");
    
    for (i = 1; i < argc; i++) {
        if (lstat(argv[i], &st) == -1) {
            perror(argv[i]);
            continue;
        }

        m = st.st_mode;

        perms[0] = S_ISDIR(m) ? 'd' : (S_ISREG(m) ? '-' : '?');
        perms[1] = (m & S_IRUSR) ? 'r' : '-';
        perms[2] = (m & S_IWUSR) ? 'w' : '-';
        perms[3] = (m & S_IXUSR) ? 'x' : '-';
        perms[4] = (m & S_IRGRP) ? 'r' : '-';
        perms[5] = (m & S_IWGRP) ? 'w' : '-';
        perms[6] = (m & S_IXGRP) ? 'x' : '-';
        perms[7] = (m & S_IROTH) ? 'r' : '-';
        perms[8] = (m & S_IWOTH) ? 'w' : '-';
        perms[9] = (m & S_IXOTH) ? 'x' : '-';
        perms[10] = '\0';

        pw = getpwuid(st.st_uid);
        if (pw != NULL) {
            snprintf(own, sizeof own, "%s", pw->pw_name);
        } else {
            snprintf(own, sizeof own, "%ld", (long)st.st_uid);
        }

        gr = getgrgid(st.st_gid);
        if (gr != NULL) {
            snprintf(grp, sizeof grp, "%s", gr->gr_name);
        } else {
            snprintf(grp, sizeof grp, "%ld", (long)st.st_gid);
        }

        if (S_ISREG(m)) {
            snprintf(sizebuf, sizeof sizebuf, "%lld", (long long)st.st_size);
        } else {
            sizebuf[0] = '\0';
        }

        tm = localtime(&st.st_mtime);
        if (tm == NULL || strftime(date, sizeof date, "%Y-%m-%d %H:%M", tm) == 0) {
            snprintf(date, sizeof date, "?");
        }

        name = basename(argv[i]);

        printf("%s %4lu %-8s %-8s %8s %16s %s\n",
               perms,
               (unsigned long)st.st_nlink,
               own,
               grp,
               sizebuf,
               date,
               name);
    }

    return 0;
}