#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <utime.h>

int main(void) {
    int fd;
    struct utimbuf t;

    mkdir("demo", 0755);
    mkdir("demo/sub", 0700);

    fd = open("demo/file.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    write(fd, "hello\n", 6);
    close(fd);

    fd = open("demo/exec.sh", O_WRONLY | O_CREAT | O_TRUNC, 0755);
    write(fd, "#!/bin/sh\nexit 3\n", 17);
    close(fd);

    fd = open("demo/locked", O_WRONLY | O_CREAT | O_TRUNC, 0600);
    close(fd);
    chmod("demo/locked", 0000);

    link("demo/file.txt", "demo/hard");
    symlink("file.txt", "demo/link");
    symlink("nowhere", "demo/broken");
    mkfifo("demo/fifo", 0644);

    t.actime = 0;
    t.modtime = 0;
    utime("demo/file.txt", &t);

    printf("./lsd demo demo/sub demo/file.txt demo/exec.sh demo/locked demo/hard demo/link demo/broken demo/fifo demo/\n");

    return 0;
}