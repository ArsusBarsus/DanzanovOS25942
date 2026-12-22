#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>

static char file_type(mode_t mode) {
    if (S_ISDIR(mode))
        return 'd';
    if (S_ISREG(mode))
        return '-';
    return '?';
}

static void prntmode(mode_t mode, char *s) {
    static const char perm[] = "rwxrwxrwx";
    int i;

    for (i = 0; i < 9; i++) {
        if (mode & (1 << (8 - i)))
            s[i] = perm[i];
        else
            s[i] = '-';
    }
    s[9] = '\0';
}

static void prntname(const char *path) {
    int i, start, end;

    end = 0;
    while (path[end] != '\0')
        end++;
    while (end > 0 && path[end - 1] == '/')
        end--;
    if (end == 0) {
        printf("%s", path);
        return;
    }
    start = 0;
    for (i = 0; i < end; i++) {
        if (path[i] == '/')
            start = i + 1;
    }
    printf("%.*s", end - start, path + start);
}

static void lstall(const char *name) {
    struct stat st;
    struct passwd *pw;
    struct group *gr;
    char mode[10];
    char *t;

    if (lstat(name, &st) == -1) {
        perror(name);
        return;
    }
    prntmode(st.st_mode, mode);
    t = ctime(&st.st_mtime);
    if (t != NULL)
        t += 4;

    pw = getpwuid(st.st_uid);
    gr = getgrgid(st.st_gid);

    printf("%c%s %5ld %-8s %-8s ", file_type(st.st_mode), mode,
        (long)st.st_nlink,
        pw != NULL ? pw->pw_name : "?",
        gr != NULL ? gr->gr_name : "?");
    if (S_ISREG(st.st_mode))
        printf("%8ld  ", (long)st.st_size);
    else
        printf("          ");
    if (t != NULL)
        printf("%.12s  ", t);
    prntname(name);
    printf("\n");
}

int main(int argc, char *argv[]) {
    int i;

    if (argc < 2) {
        fprintf(stderr, "использование: %s файл...\n", argv[0]);
        return 1;
    }
    for (i = 1; i < argc; i++)
        lstall(argv[i]);
    return 0;
}

