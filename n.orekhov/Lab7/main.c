#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>

#define MAX_LINES 1000
#define MAX_LENGTH 1024

const char *filename_to_cat = NULL;

void handle_alarm(int sig)
{
    (void)sig;
    if (filename_to_cat != NULL)
    {
        char command[512];

        putchar('\n');
        snprintf(command, sizeof(command), "cat \"%s\"", filename_to_cat);

        system(command);
    }

    exit(0);
}

int main(const int argc, char *argv[])
{
    off_t offsets[MAX_LINES];
    int lengths[MAX_LINES];
    int count = 0, length = 0;
    off_t start = 0;
    char buffer[MAX_LENGTH + 1];
    int ch;
    //TODO Слушает АЛЯРМ!
    signal(SIGALRM, handle_alarm);

    if (argc != 2) {
        printf("Использование: %s файл\n", argv[0]);
        return 1;
    }
    filename_to_cat = argv[1];

    int file = open(argv[1], O_RDONLY);
    if (file == -1) {
        perror("open");
        return 1;
    }
    struct stat st;
    if (fstat(file, &st) == -1) {
        perror("fstat");
        close(file);
        return 1;
    }
    if (st.st_size == 0) {
        printf("Файл пуст.\n");
        close(file);
        return 0;
    }

    size_t size = (size_t)st.st_size;
    const char *data = mmap(NULL, size, PROT_READ, MAP_PRIVATE, file, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        close(file);
        return 1;
    }
    close(file);

    for (size_t pos = 0; pos < size; pos++) {
        if (count == MAX_LINES || length == MAX_LENGTH) {
            printf("Допускается до %d строк длиной до %d байт.\n",
                   MAX_LINES, MAX_LENGTH);
            munmap((void *)data, size);
            return 1;
        }
        length++;
        if (data[pos] == '\n') {
            offsets[count] = start;
            lengths[count] = length;
            count++;
            start = (off_t)(pos + 1);
            length = 0;
        }
    }

    if (length > 0) {
        offsets[count] = start;
        lengths[count] = length;
        count++;
    }

    printf("Строка\tСмещение\tДлина\n");
    for (int i = 0; i < count; i++)
        printf("%d\t%lld\t\t%d\n", i + 1,
               (long long)offsets[i], lengths[i]);



    while (1) {
        //TODO АЛЯРМ!
        alarm(5);

        int number, used = 0;
        printf("Номер строки (0 — выход): ");
        fflush(stdout);

        while ((ch = getchar()) != EOF && ch != '\n') {
            if (used < MAX_LENGTH)
                buffer[used++] = (char)ch;
            alarm(0);
        }
        if (ch == EOF && used == 0)
            break;
        buffer[used] = '\0';

        if (sscanf(buffer, "%d", &number) != 1 ||
            number < 0 || number > count) {
            printf("Неверный номер.\n");
            continue;
        }
        if (number == 0)
            break;

        int i = number - 1;
        fwrite(data + offsets[i], 1, (size_t)lengths[i], stdout);
        if (data[offsets[i] + lengths[i] - 1] != '\n')
            printf("\n");
    }

    alarm(0);
    munmap((void *)data, size);
    return 0;
}
