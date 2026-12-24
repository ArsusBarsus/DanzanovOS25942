#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>

#define MAX_LINES 1000
#define MAX_LENGTH 1024

const char *filename_to_cat = NULL;

void handle_alarm(int sig)
{
    if (filename_to_cat != NULL)
    {
        char command[512];

        write(STDOUT_FILENO, "\n", 1);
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
    char ch, buffer[MAX_LENGTH + 1];
    ssize_t result = 0;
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
    while ((result = read(file, &ch, 1)) > 0) {
        if (count == MAX_LINES || length == MAX_LENGTH) {
            printf("Допускается до %d строк длиной до %d байт.\n",
                   MAX_LINES, MAX_LENGTH);
            close(file);
            return 1;
        }
        length++;
        if (ch == '\n') {
            offsets[count] = start;
            lengths[count] = length;
            count++;
            start = lseek(file, 0L, SEEK_CUR);
            if (start == -1) {
                perror("lseek");
                close(file);
                return 1;
            }
            length = 0;
        }
    }
    if (result == -1) {
        perror("read");
        close(file);
        return 1;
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

        while ((result = read(STDIN_FILENO, &ch, 1)) > 0 && ch != '\n') {
            if (used < MAX_LENGTH)
                buffer[used++] = ch;
                alarm(0);
        }
        if (result <= 0 && used == 0)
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
        if (lseek(file, offsets[i], SEEK_SET) == -1) {
            perror("lseek");
            close(file);
            return 1;
        }

        used = 0;
        while (used < lengths[i]) {
            result = read(file, buffer + used, lengths[i] - used);
            if (result <= 0) {
                printf("Не удалось прочитать строку.\n");
                close(file);
                return 1;
            }
            used += result;
        }
        buffer[used] = '\0';
        printf("%s", buffer);
        if (buffer[used - 1] != '\n')
            printf("\n");
    }

    close(file);
    return 0;
}
