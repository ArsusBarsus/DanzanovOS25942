#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pwd.h>     
#include <grp.h>      
#include <time.h>     
#include <string.h>   
#include <libgen.h>

void process(char *path) {
    struct stat st;
    lstat(path, &st);                

    char mode_str[11];  
    if ((st.st_mode & S_IFMT) == S_IFDIR)   // file type 
        mode_str[0] = 'd';
    else if((st.st_mode & S_IFMT) == S_IFREG)
        mode_str[0] = '-';
    else
        mode_str[0] = '?';
                                
    if (st.st_mode & S_IRUSR)   // owner permissions
        mode_str[1] = 'r';
    else
        mode_str[1] = '-';
    if (st.st_mode & S_IWUSR) 
        mode_str[2] = 'w';
    else
        mode_str[2] = '-';
    if (st.st_mode & S_IXUSR) 
        mode_str[3] = 'x';
    else
        mode_str[3] = '-';
                                
    if (st.st_mode & S_IRGRP)   // group permissions
        mode_str[4] = 'r';
    else
        mode_str[4] = '-';
    if (st.st_mode & S_IWGRP) 
        mode_str[5] = 'w';
    else
        mode_str[5] = '-';
    if (st.st_mode & S_IXGRP) 
        mode_str[6] = 'x';
    else
        mode_str[6] = '-';
                                
    if (st.st_mode & S_IROTH)   // other permission
        mode_str[7] = 'r';
    else
        mode_str[7] = '-';
    if (st.st_mode & S_IWOTH) 
        mode_str[8] = 'w';
    else
        mode_str[8] = '-';
    if (st.st_mode & S_IXOTH) 
        mode_str[9] = 'x';
    else
        mode_str[9] = '-';
    mode_str[10] = '\0';

    struct passwd *pw = getpwuid(st.st_uid);
    struct group *gr = getgrgid(st.st_gid);
    char *user_name = pw->pw_name;
    char *group_name = gr->gr_name;

    char size_buf[24] = "";
    if((st.st_mode & S_IFMT) == S_IFREG)
        snprintf(size_buf, sizeof(size_buf), "%lld", (long long)st.st_size);

    char time_buf[32];
    struct tm *tm_info = localtime(&st.st_mtime);
    strftime(time_buf, sizeof(time_buf), "%b %d %H:%M", tm_info);

    char *copy = strdup(path);
    char *path_name = basename(copy);


    printf("%s %3d %-10s %-10s %-10s %-10s %s\n", mode_str, st.st_nlink, user_name, group_name, size_buf, time_buf, path_name);
}



int main(int argc, char* argv[]) { 

    if (argc == 1) {
        process(".");
    }
    else {
        for (int i = 1; i < argc; i++) {
            process(argv[i]);
        }
    }

    return 0;
}
