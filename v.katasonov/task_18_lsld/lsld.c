#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>

long long get_dir_size(const char *path) {
    long long total = 0;
    DIR *dir = opendir(path);
    struct dirent *e;
    struct stat st;
    char full[4096];
    if (!dir) return 0;

    while ((e = readdir(dir)))
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
            snprintf(full, sizeof full, "%s/%s", path, e->d_name);
            if (lstat(full, &st) == 0)
                total += S_ISDIR(st.st_mode) ? get_dir_size(full)
                       : S_ISREG(st.st_mode) ? (long long)st.st_size : 0;
        }

    closedir(dir);
    return total;
}

static void ls(const char *path) {
    struct stat st;

    if (lstat(path, &st) == -1) {
        perror(path);
        return;
    }

    // type
    char type;
    if (S_ISDIR(st.st_mode)) type = 'd';
    else if (S_ISREG(st.st_mode)) type = '-';
    else type = '?';

    // permissions
    char perms[10];
    perms[0] = (st.st_mode & S_IRUSR) ? 'r' : '-';
    perms[1] = (st.st_mode & S_IWUSR) ? 'w' : '-';
    perms[2] = (st.st_mode & S_IXUSR) ? 'x' : '-';
    perms[3] = (st.st_mode & S_IRGRP) ? 'r' : '-';
    perms[4] = (st.st_mode & S_IWGRP) ? 'w' : '-';
    perms[5] = (st.st_mode & S_IXGRP) ? 'x' : '-';
    perms[6] = (st.st_mode & S_IROTH) ? 'r' : '-';
    perms[7] = (st.st_mode & S_IWOTH) ? 'w' : '-';
    perms[8] = (st.st_mode & S_IXOTH) ? 'x' : '-';
    perms[9] = '\0';

    // user
    struct passwd *pw = getpwuid(st.st_uid);
    const char *user = pw ? pw->pw_name : "?";

    // group
    struct group *gr = getgrgid(st.st_gid);
    const char *group = gr ? gr->gr_name : "?";

    // size
    char sizebuf[16];
    if (S_ISREG(st.st_mode)) {
        snprintf(sizebuf, sizeof(sizebuf), "%ld", (long)st.st_size);
    } else if (S_ISDIR(st.st_mode)) {
        long long total = get_dir_size(path);
        snprintf(sizebuf, sizeof(sizebuf), "%ld", total);
    } else {
        sizebuf[0] = '\0';
    }

    // mtime
    char timebuf[64];
    struct tm *tm_info = localtime(&st.st_mtime);
    if (tm_info)
        strftime(timebuf, sizeof(timebuf), "%b %e %H:%M", tm_info);
    else
        strcpy(timebuf, "unknown");

    // name
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;


    printf("| %-1.1c | %-9.9s | %-10.10s | %-10.10s | %10.10s | %-15.15s | %-16.16s |\n",
           type, perms, user, group, sizebuf, timebuf, name);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s file...\n", argv[0]);
        return 1;
    }

    printf("| T | PERMS     | USER       | GROUP      |       SIZE | MTIME           | NAME             |\n");

    for (int i = 1; i < argc; i++) {
        ls(argv[i]);
    }

    return 0;
}