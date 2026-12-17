#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Node {
    char *str;          
    struct Node *next;  
};

static char *read_line(FILE *f)
{
    size_t cap = 64;        /* начальная ёмкость */
    size_t len = 0;
    char *buf = malloc(cap);
    int c;

    if (buf == NULL)
        return NULL;

    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') {
            /* нужен ещё 1 байт под '\n' и 1 под '\0' */
            if (len + 2 > cap) {
                char *nb = realloc(buf, len + 2);
                if (nb == NULL) { free(buf); return NULL; }
                buf = nb;
            }
            buf[len++] = '\n';
            break;
        }

        /* нужен байт под символ и байт под '\0' */
        if (len + 2 > cap) {
            size_t ncap = cap * 2;
            char *nb;
            while (ncap < len + 2)
                ncap *= 2;
            nb = realloc(buf, ncap);
            if (nb == NULL) { free(buf); return NULL; }
            buf = nb;
            cap = ncap;
        }
        buf[len++] = (char)c;
    }

    /* EOF без единого прочитанного символа — строки нет */
    if (c == EOF && len == 0) {
        free(buf);
        return NULL;
    }

    buf[len] = '\0';
    return buf;
}

int main(void)
{
    struct Node *head = NULL;
    struct Node *tail = NULL;

    for (;;) {
        char *line = read_line(stdin);
        if (line == NULL)
            break;

        /* Точка в начале строки — сигнал конца ввода */
        if (line[0] == '.') {
            free(line);
            break;
        }

        struct Node *node = malloc(sizeof *node);
        if (node == NULL) {
            perror("malloc");
            free(line);
            break;
        }
        node->str  = line;   /* строка уже в отдельном malloc-блоке */
        node->next = NULL;

        /* Вставка в хвост — сохраняет порядок ввода */
        if (head == NULL)
            head = tail = node;
        else {
            tail->next = node;
            tail = node;
        }
    }

    /* Вывод всех строк */
    for (struct Node *p = head; p != NULL; p = p->next)
        fputs(p->str, stdout);

    /* Освобождение памяти */
    struct Node *p = head;
    while (p != NULL) {
        struct Node *next = p->next;
        free(p->str);
        free(p);
        p = next;
    }

    return EXIT_SUCCESS;
}