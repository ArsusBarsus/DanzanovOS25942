#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <libgen.h>
#include <unistd.h>

void format_mode(mode_t mode, char out[11]) {
    /* 1. Тип файла */
    if (S_ISDIR(mode)) {
        out[0] = 'd';
    } else if (S_ISREG(mode)) {
        out[0] = '-';
    } else {
        out[0] = '?';
    }

    /* 2. Права доступа: владелец, группа, остальные */
    out[1] = (mode & S_IRUSR) ? 'r' : '-';
    out[2] = (mode & S_IWUSR) ? 'w' : '-';
    out[3] = (mode & S_IXUSR) ? 'x' : '-';

    out[4] = (mode & S_IRGRP) ? 'r' : '-';
    out[5] = (mode & S_IWGRP) ? 'w' : '-';
    out[6] = (mode & S_IXGRP) ? 'x' : '-';

    out[7] = (mode & S_IROTH) ? 'r' : '-';
    out[8] = (mode & S_IWOTH) ? 'w' : '-';
    out[9] = (mode & S_IXOTH) ? 'x' : '-';

    out[10] = '\0';
}

void print_file_info(const char *path) {
    struct stat st;
    if (lstat(path, &st) == -1) {
        perror(path);
        return;
    }

    char perms[11];
    format_mode(st.st_mode, perms);

    /* Имя собственника */
    char owner_buf[32];
    struct passwd *pw = getpwuid(st.st_uid);
    if (pw != NULL) {
        snprintf(owner_buf, sizeof(owner_buf), "%s", pw->pw_name);
    } else {
        snprintf(owner_buf, sizeof(owner_buf), "%lu", (unsigned long)st.st_uid);
    }

    /* Имя группы */
    char group_buf[32];
    struct group *gr = getgrgid(st.st_gid);
    if (gr != NULL) {
        snprintf(group_buf, sizeof(group_buf), "%s", gr->gr_name);
    } else {
        snprintf(group_buf, sizeof(group_buf), "%lu", (unsigned long)st.st_gid);
    }

    /* Размер только для обычных файлов, иначе пустое поле */
    char size_buf[24];
    if (S_ISREG(st.st_mode)) {
        snprintf(size_buf, sizeof(size_buf), "%lld", (long long)st.st_size);
    } else {
        size_buf[0] = '\0';
    }

    /* Дата модификации (st_mtime) */
    char time_buf[32];
    struct tm *tm_info = localtime(&st.st_mtime);
    if (tm_info != NULL) {
        strftime(time_buf, sizeof(time_buf), "%b %e %H:%M", tm_info);
    } else {
        snprintf(time_buf, sizeof(time_buf), "??? ?? ??:??");
    }

    /* Извлекаем только базовое имя файла из пути */
    char *path_copy = strdup(path);
    const char *base_name = (path_copy != NULL) ? basename(path_copy) : path;

    printf("%s %3lu %-8s %-8s %10s %s %s\n",
           perms,
           (unsigned long)st.st_nlink,
           owner_buf,
           group_buf,
           size_buf,
           time_buf,
           base_name);

    free(path_copy);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        /* Если аргументы не переданы, по аналогии с ls -ld выводим текущий каталог "." */
        print_file_info(".");
        return 0;
    }

    for (int i = 1; i < argc; i++) {
        print_file_info(argv[i]);
    }

    return 0;
}
