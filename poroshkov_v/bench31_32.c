#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { RUNS = 3, LINES = 200000, TIMEOUT_MS = 60000, MAX_CLIENTS = 32 };
static const char line[] = "hello from client abcdefghijklmnopqrstuvwxyz\n";

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1000000.0;
}

static pid_t start(const char *program, const char *socket_path,
                   int input, int output, int pipe_read)
{
    pid_t pid = fork();
    if (pid != 0)
        return pid;

    close(pipe_read);
    if ((input != -1 && dup2(input, STDIN_FILENO) == -1) ||
        (output != -1 && dup2(output, STDOUT_FILENO) == -1)) {
        perror("dup2");
        _exit(126);
    }
    execl(program, program, socket_path, (char *)NULL);
    perror(program);
    _exit(127);
}

static int wait_ready(const char *path)
{
    struct timespec pause = {0, 10000000};
    const double deadline = now_ms() + 5000;
    struct stat info;

    while (now_ms() < deadline) {
        if (stat(path, &info) == 0 && S_ISSOCK(info.st_mode)) {
            /* bind() creates the path just before listen(). */
            nanosleep(&pause, NULL);
            return 0;
        }
        nanosleep(&pause, NULL);
    }
    return -1;
}

static int wait_for(pid_t pid)
{
    int status;
    pid_t result;
    do {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);
    return result == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int run(int task, int count, const char *socket_path, const char *input_path)
{
    char server[32], client[32], buffer[8192];
    int output[2], input[MAX_CLIENTS];
    pid_t clients[MAX_CLIENTS];
    size_t received = 0;
    const size_t expected = count * LINES * (sizeof(line) - 1);
    double elapsed = 0;
    int ok = 0;

    for (int i = 0; i < count; ++i) {
        input[i] = -1;
        clients[i] = -1;
    }
    snprintf(server, sizeof(server), "./task%d/%d_server", task, task);
    snprintf(client, sizeof(client), "./task%d/%d_client", task, task);
    if (pipe(output) == -1) {
        perror("pipe");
        return 0;
    }
    if (fcntl(output[1], F_SETFD, FD_CLOEXEC) == -1) {
        perror("fcntl");
        close(output[0]);
        close(output[1]);
        return 0;
    }
    pid_t server_pid = start(server, socket_path, -1, output[1], output[0]);
    close(output[1]);
    if (server_pid == -1 || wait_ready(socket_path) == -1)
        goto cleanup;

    for (int i = 0; i < count; ++i) {
        input[i] = open(input_path, O_RDONLY);
        if (input[i] == -1 || fcntl(input[i], F_SETFD, FD_CLOEXEC) == -1)
            goto cleanup;
    }

    const double started = now_ms();
    for (int i = 0; i < count; ++i) {
        clients[i] = start(client, socket_path, input[i], -1, output[0]);
        if (clients[i] == -1)
            goto cleanup;
    }

    struct pollfd stream = {output[0], POLLIN, 0};
    while (received < expected) {
        int remaining = (int)(TIMEOUT_MS - (now_ms() - started));
        if (remaining <= 0 || poll(&stream, 1, remaining) <= 0)
            goto cleanup;
        ssize_t n = read(output[0], buffer, sizeof(buffer));
        if (n <= 0)
            goto cleanup;
        received += (size_t)n;
    }
    elapsed = now_ms() - started;

    ok = received == expected;
    for (int i = 0; i < count; ++i) {
        if (!wait_for(clients[i]))
            ok = 0;
        clients[i] = -1;
    }

cleanup:
    close(output[0]);
    for (int i = 0; i < count; ++i) {
        if (input[i] != -1)
            close(input[i]);
        if (clients[i] > 0) {
            kill(clients[i], SIGTERM);
            wait_for(clients[i]);
        }
    }
    if (server_pid > 0) {
        kill(server_pid, SIGTERM);
        wait_for(server_pid);
    }
    unlink(socket_path);
    if (ok)
        printf("%d: %d clients, %.2f ms, %zu bytes\n", task, count, elapsed, received);
    else
        fprintf(stderr, "%d: failed (%zu of %zu bytes)\n", task, received, expected);
    return ok;
}

int main(int argc, char *argv[])
{
    int count = 2;
    if (argc > 1) {
        char *end;
        long value = strtol(argv[1], &end, 10);
        if (argc != 2 || *end || value < 1 || value > MAX_CLIENTS) {
            fprintf(stderr, "Usage: %s [clients: 1-%d]\n", argv[0], MAX_CLIENTS);
            return 1;
        }
        count = (int)value;
    }

    char dir[] = "/tmp/osbench.XXXXXX";
    char input_path[64], socket_path[64];
    if (mkdtemp(dir) == NULL) {
        perror("mkdtemp");
        return 1;
    }
    snprintf(input_path, sizeof(input_path), "%s/input", dir);
    snprintf(socket_path, sizeof(socket_path), "%s/socket", dir);

    FILE *input = fopen(input_path, "w");
    int ok = input != NULL;
    if (input) {
        for (int i = 0; i < LINES && ok; ++i)
            ok = fputs(line, input) != EOF;
        if (fclose(input) == EOF)
            ok = 0;
    }
    if (!ok)
        fputs("Could not create benchmark input\n", stderr);
    for (int i = 0; i < RUNS && ok; ++i) {
        int first = i % 2 == 0 ? 31 : 32;
        int second = first == 31 ? 32 : 31;
        ok = run(first, count, socket_path, input_path) &&
             run(second, count, socket_path, input_path);
    }
    unlink(input_path);
    rmdir(dir);
    return ok ? 0 : 1;
}
