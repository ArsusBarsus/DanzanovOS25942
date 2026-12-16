#include <errno.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define SIX_MONTHS  (180L * 24 * 60 * 60)

char get_file_type(mode_t mode) {
  if (S_ISREG(mode)) return '-';
  if (S_ISDIR(mode)) return 'd';
  return '?';
}

int get_permissions(mode_t mode, char perms[]) {
  if (perms == NULL) {
    fprintf(stderr, "perms array is not initialized\n");
    return 0;
  }

  perms[0] = get_file_type(mode);

  perms[1] = (mode & S_IRUSR) ? 'r' : '-';
  perms[2] = (mode & S_IWUSR) ? 'w' : '-';
  perms[3] = (mode & S_IXUSR) ? 'x' : '-';

  perms[4] = (mode & S_IRGRP) ? 'r' : '-';
  perms[5] = (mode & S_IWGRP) ? 'w' : '-';
  perms[6] = (mode & S_IXGRP) ? 'x' : '-';

  perms[7] = (mode & S_IROTH) ? 'r' : '-';
  perms[8] = (mode & S_IWOTH) ? 'w' : '-';
  perms[9] = (mode & S_IXOTH) ? 'x' : '-';

  return 1;
}

int lsld(char *name, char *path, time_t now) {
  if (path == NULL) {
    return 0;
  }

  struct stat st;
  char perms[11];

  if (lstat(path, &st) != 0) {
    fprintf(stderr, "%s: cannot access '%s': %s\n", name, path, strerror(errno));
    return 0;
  }

  if (!get_permissions(st.st_mode, perms)) {
    return 0;
  }
  perms[10] = '\0';

  printf("%-10s %4lu ", perms, (unsigned long)st.st_nlink);

  struct passwd *pw = getpwuid(st.st_uid);
  struct group *gr = getgrgid(st.st_gid);

  if (pw == NULL) {
    printf("%-8u ", (unsigned int)st.st_uid);
  } else {
    printf("%-8s ", pw->pw_name);
  }

  if (gr == NULL) {
    printf("%-8u ", (unsigned int)st.st_gid);
  } else {
    printf("%-8s ", gr->gr_name);
  }

  char size_buf[32];
  if (S_ISREG(st.st_mode)) {
    snprintf(size_buf, sizeof(size_buf), "%lld", (long long)st.st_size);
  } else {
    size_buf[0] = '\0';
  }
  printf("%8s ", size_buf);

  char time_buf[64];
  struct tm *tm_info = localtime(&st.st_mtime);

  if (tm_info == NULL) {
    printf("%-12lld ", (long long)st.st_mtime);
  } else {
    if ((st.st_mtime < now - SIX_MONTHS) || (st.st_mtime > now)) {
      strftime(time_buf, sizeof(time_buf), "%b %e  %Y", tm_info);
    } else {
      strftime(time_buf, sizeof(time_buf), "%b %e %H:%M", tm_info);
    }
    printf("%-12s ", time_buf);
  }

  size_t path_len = strlen(path);
  while (path_len > 1 && path[path_len - 1] == '/') {
    path_len--;
  }

  const char *slash = NULL;
  for (size_t i = 0; i < path_len; ++i) {
    if (path[i] == '/') {
      slash = &path[i];
    }
  }

  const char *file_name = slash ? (slash + 1) : path;
  size_t name_len = (size_t)(path + path_len - file_name);
  if (name_len == 0) {
    file_name = "/";
    name_len = 1;
  }

  printf("%.*s\n", (int)name_len, file_name);

  return 1;
}

int main(int argc, char *argv[]) {
  time_t now;
  time(&now);
  int exit_code = EXIT_SUCCESS;

  if (argc < 2) {
    if (!lsld(argv[0], ".", now)) {
      exit_code = EXIT_FAILURE;
    }
  }

  for (int i = 1; i < argc; ++i) {
    if (!lsld(argv[0], argv[i], now)) {
      exit_code = EXIT_FAILURE;
    }
  }

  return exit_code;
}