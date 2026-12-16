#define _POSIX_C_SOURCE 200809L // <--- Тут он правда нужен, не нейронка!
#include <grp.h>
#include <inttypes.h>
#include <libgen.h>
#include <limits.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>

enum { NUMBER_BUFFER_SIZE = sizeof(uintmax_t) * CHAR_BIT + 2 };

static void format_mode(mode_t mode, char text[11])
{
    text[0] = '?';
    if (S_ISDIR(mode)) {
        text[0] = 'd';
    } else if (S_ISREG(mode)) {
        text[0] = '-';
    }

    const mode_t bits[] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };
    const char symbols[] = "rwxrwxrwx";
    for (size_t i = 0; i < sizeof(bits) / sizeof(bits[0]); ++i) {
        text[i + 1] = (mode & bits[i]) ? symbols[i] : '-';
    }
    text[10] = '\0';
}

static int list_path(char *path)
{
    struct stat status;
    if (lstat(path, &status) == -1) {
        perror(path);
        return -1;
    }

    char mode[11];
    format_mode(status.st_mode, mode);

    const struct passwd *owner = getpwuid(status.st_uid);
    const struct group *group = getgrgid(status.st_gid);
    char uid[NUMBER_BUFFER_SIZE];
    char gid[NUMBER_BUFFER_SIZE];
    if (owner == NULL) {
        snprintf(uid, sizeof(uid), "%ju", (uintmax_t)status.st_uid);
    }
    if (group == NULL) {
        snprintf(gid, sizeof(gid), "%ju", (uintmax_t)status.st_gid);
    }

    char size[NUMBER_BUFFER_SIZE] = "";
    if (S_ISREG(status.st_mode)) {
        snprintf(size, sizeof(size), "%jd", (intmax_t)status.st_size);
    }

    struct tm modified;
    char date[64];
    const char *date_text = "?";
    if (localtime_r(&status.st_mtime, &modified) != NULL &&
        strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", &modified) != 0) {
        date_text = date;
    }

    if (printf("%s %6ju %-16s %-16s %12s %-19s %s\n",
               mode, (uintmax_t)status.st_nlink,
               owner != NULL ? owner->pw_name : uid,
               group != NULL ? group->gr_name : gid,
               size, date_text, basename(path)) < 0) {
        perror("printf");
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    char current_directory[] = ".";
    char *default_paths[] = {current_directory};
    char **paths = argc > 1 ? argv + 1 : default_paths;
    int count;

    if (argc > 1) {
        paths = argv + 1;
        count = argc - 1;
    } else {
        paths = default_paths;
        count = 1;
    }


    int result = EXIT_SUCCESS;
    for (int i = 0; i < count; ++i) {
        if (list_path(paths[i]) == -1) {
            result = EXIT_FAILURE;
        }
    }

    if (fflush(stdout) == EOF) {
        perror("fflush");
        return EXIT_FAILURE;
    }
    return result;
}
