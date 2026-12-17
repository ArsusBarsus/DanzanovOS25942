#define _POSIX_C_SOURCE 200809L
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <string.h>
#include <dirent.h>


int main(int args, char *argv[]) {
    
    for (int i = 1; i < args; i++) {
        struct stat st;
        char *filename = argv[i];
	

	char b[11] = "----------";

        if (lstat(filename, &st) == 0) {
            
            if (S_ISREG(st.st_mode)) {
                b[0] = '-';
            } else if (S_ISDIR(st.st_mode)) {
                b[0] = 'd';
            } else {
                b[0] = '?';
            }

            
            if (st.st_mode & S_IRUSR) b[1] = 'r';
            if (st.st_mode & S_IWUSR) b[2] = 'w';
            if (st.st_mode & S_IXUSR) b[3] = 'x';

            if (st.st_mode & S_IRGRP) b[4] = 'r';
            if (st.st_mode & S_IWGRP) b[5] = 'w';
            if (st.st_mode & S_IXGRP) b[6] = 'x';

            if (st.st_mode & S_IROTH) b[7] = 'r';
            if (st.st_mode & S_IWOTH) b[8] = 'w';
            if (st.st_mode & S_IXOTH) b[9] = 'x';


            int links = st.st_nlink;

            struct passwd *pw = getpwuid(st.st_uid);
            struct group *gr = getgrgid(st.st_gid);


            char size_str[32] = "";
	    if (S_ISREG(st.st_mode)) {
		    snprintf(size_str, sizeof(size_str), "%lld", (long long)st.st_size);
	    }

 
            char time[20];
            struct tm *timeinfo =localtime(&st.st_mtime);
            strftime(time, sizeof(time), "%Y-%m-%d %H:%M", timeinfo);

            char *base_name = strrchr(filename, '/');
            if (base_name) {
                base_name++;
            } else {
                base_name = (char *)filename;
            }


            printf("%s %2d %-5s %-5s %8s %s %s\n", b, links,
                pw ? pw->pw_name : "unknown",
                gr ? gr->gr_name : "unknown",
                size_str, time, base_name);


            



        }    


    }
    
    return 0;

}
