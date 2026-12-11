
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <string.h>

int main(int argc, char *argv[])
{
    struct stat st;
    struct passwd *pw;
    struct group *gr;
    struct tm *tm_info;

    char permissions[11];
    char date[20];

    if (argc < 2){
        printf("help: %s file1, file2 ...\n", argv[0]);
        return 0;
    }

    // Заголовок таблицы
    printf("%-10s %4s %-12s %-12s %10s %-18s %s\n",
           "Permissions", "Links", "Owner", "Group",
           "Size", "Date", "File name");

    for (int i = 1; i < argc; i++) {
        if (stat(argv[i], &st) == -1) {
            perror(argv[i]);
            continue;
        }

        if (S_ISDIR(st.st_mode))
            permissions[0] = 'd';
        else if (S_ISREG(st.st_mode))
            permissions[0] = '-';
        else
            permissions[0] = '?';

        permissions[1] = (st.st_mode & S_IRUSR) ? 'r' : '-';
        permissions[2] = (st.st_mode & S_IWUSR) ? 'w' : '-';
        permissions[3] = (st.st_mode & S_IXUSR) ? 'x' : '-';

        permissions[4] = (st.st_mode & S_IRGRP) ? 'r' : '-';
        permissions[5] = (st.st_mode & S_IWGRP) ? 'w' : '-';
        permissions[6] = (st.st_mode & S_IXGRP) ? 'x' : '-';

        permissions[7] = (st.st_mode & S_IROTH) ? 'r' : '-';
        permissions[8] = (st.st_mode & S_IWOTH) ? 'w' : '-';
        permissions[9] = (st.st_mode & S_IXOTH) ? 'x' : '-';

        permissions[10] = '\0';

        pw = getpwuid(st.st_uid);

        gr = getgrgid(st.st_gid);

        tm_info = localtime(&st.st_mtime);

        strftime(date, sizeof(date),"%d.%m.%Y %H:%M", tm_info);

        char *filename = strrchr(argv[i], '/');

        if (filename != NULL)
            filename++;
        else
            filename = argv[i];

        printf("%-10s %4ld %-12s %-12s ", permissions, (long)st.st_nlink,( pw ? pw->pw_name : "unknown"), (gr ? gr->gr_name : "unknown") );

        if (S_ISREG(st.st_mode))  printf("%10ld ", (long)st.st_size);
        else printf("%10s ", "");

        printf("%-18s %s\n", date, filename);
    }

    return 0;
}
