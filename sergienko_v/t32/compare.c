#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/un.h>

#define TOTAL 100
#define PARALLEL 5
#define REPEATS 3

double now(void)
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return t.tv_sec + t.tv_usec / 1000000.0;
}

void stop_server(pid_t pid)
{
    int status;
    kill(pid, SIGTERM);
    while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {}
}

int wait_ready(const char* path)
{
    struct sockaddr_un addr = { 0 };
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    for (int i = 0; i < 200; ++i)
    {
        int fd = socket(AF_UNIX, SOCK_STREAM, 0);

        if (fd != -1)
        {
            if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == 0)
            {
                close(fd);
                return 1;
            }
            close(fd);
        }

        usleep(10000);
    }

    return 0;
}

double test(const char* server_file, const char* client_file,
    const char* path)
{
    FILE* output = tmpfile();
    if (output == NULL) { perror("tmpfile"); return -1; }

    int fd = fileno(output);
    unlink(path);

    pid_t server = fork();

    if (server == -1)
    {
        perror("fork");
        fclose(output);
        return -1;
    }

    if (server == 0)
    {
        if (dup2(fd, STDOUT_FILENO) == -1) _exit(127);
        fclose(output);
        execl(server_file, server_file, (char*)NULL);
        perror("execl server");
        _exit(127);
    }

    if (!wait_ready(path))
    {
        fprintf(stderr, "Server not ready: %s\n", server_file);
        stop_server(server);
        fclose(output);
        return -1;
    }

    double start = now();
    int ok = 1;

    for (int i = 0; i < TOTAL && ok; i += PARALLEL)
    {
        pid_t clients[PARALLEL];
        int launched = 0;

        for (int j = 0; j < PARALLEL; ++j)
        {
            pid_t pid = fork();

            if (pid == -1)
            {
                perror("fork");
                ok = 0;
                break;
            }

            if (pid == 0)
            {
                execl(client_file, client_file, path,
                    "Hello WoRld 123", (char*)NULL);
                perror("execl client");
                _exit(127);
            }

            clients[launched++] = pid;
        }

        for (int j = 0; j < launched; ++j)
        {
            int status = 0;
            pid_t w;

            do {
                w = waitpid(clients[j], &status, 0);
            } while (w == -1 && errno == EINTR);

            if (w == -1 || !WIFEXITED(status) ||
                WEXITSTATUS(status) != 0)
                ok = 0;
        }
    }

    int lines = 0;
    off_t offset = 0;
    char buf[512];
    double deadline = now() + 10.0;

    while (ok && lines < TOTAL)
    {
        ssize_t n = pread(fd, buf, sizeof(buf), offset);

        if (n > 0)
        {
            for (ssize_t i = 0; i < n; ++i)
                if (buf[i] == '\n') ++lines;

            offset += n;
        }
        else if (n == -1 && errno != EINTR)
        {
            perror("pread");
            ok = 0;
        }
        else
        {
            if (now() > deadline) { ok = 0; break; }
            usleep(1000);
        }
    }

    double elapsed = (now() - start) * 1000.0;

    stop_server(server);
    fclose(output);

    if (!ok || lines != TOTAL)
    {
        fprintf(stderr, "%s: received %d of %d messages\n",
            server_file, lines, TOTAL);
        return -1;
    }

    return elapsed;
}

int main(void)
{
    double sum31 = 0, sum32 = 0;

    printf("Clients: %d, parallel: %d\n", TOTAL, PARALLEL);

    for (int i = 1; i <= REPEATS; ++i)
    {
        double t31 = test("../t31/server", "../t31/client",
            "task31.sock");

        double t32 = test("./server", "./client",
            "task32.sock");

        if (t31 < 0 || t32 < 0) return 1;

        printf("Test %d: poll = %.3f ms, SIGIO = %.3f ms\n",
            i, t31, t32);

        sum31 += t31;
        sum32 += t32;
    }

    double avg31 = sum31 / REPEATS;
    double avg32 = sum32 / REPEATS;

    printf("\nAverage:\n");
    printf("31 (poll): %.3f ms\n", avg31);
    printf("32 (SIGIO): %.3f ms\n", avg32);

    if (avg31 < avg32)
        printf("31 faster by %.3f ms\n", avg32 - avg31);
    else if (avg32 < avg31)
        printf("32 faster by %.3f ms\n", avg31 - avg32);
    else
        printf("Same measured time\n");

    return 0;
}
