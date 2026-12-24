#include <aio.h>
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

enum { MAX_CLIENTS = 32 };

struct client {
    int active;
    struct aiocb read_request;
    char buffer[4096];
};

static struct client clients[MAX_CLIENTS];

static void queued_signal(int sig, siginfo_t *info, void *context) {
    (void)sig;
    (void)info;
    (void)context;
}

static void *accept_clients(void *arg) {
    int server = *(int *)arg;

    for (;;) {
        int fd = accept(server, NULL, NULL);
        if (fd == -1) {
            if (errno == EINTR || errno == ECONNABORTED) {
                continue;
            }
            perror("accept");
        }

        union sigval value;
        value.sival_int = fd;
        if (sigqueue(getpid(), SIGRTMIN, value) == -1) {
            perror("sigqueue");
            if (fd >= 0) {
                close(fd);
            }
            kill(getpid(), SIGTERM);
            return NULL;
        }
        if (fd == -1) {
            return NULL;
        }
    }
}

static void add_client(int fd) {
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        struct client *client = &clients[i];
        if (client->active) {
            continue;
        }

        struct aiocb *request = &client->read_request;
        memset(request, 0, sizeof(*request));
        request->aio_fildes = fd;
        request->aio_buf = client->buffer;
        request->aio_nbytes = sizeof(client->buffer);
        request->aio_sigevent.sigev_notify = SIGEV_SIGNAL;
        request->aio_sigevent.sigev_signo = SIGRTMIN + 1;
        request->aio_sigevent.sigev_value.sival_int = i;

        if (aio_read(request) == 0) {
            client->active = 1;
        } else {
            perror("aio_read");
            close(fd);
        }
        return;
    }

    fputs("Слишком много клиентов\n", stderr);
    close(fd);
}

static int finish_read(int i) {
    struct client *client = &clients[i];
    struct aiocb *request = &client->read_request;

    int error = aio_error(request);
    if (error == EINPROGRESS) {
        return 0;
    }
    ssize_t length = aio_return(request);
    if (error > 0) {
        fprintf(stderr, "aio_read: %s\n", strerror(error));
    }

    if (length > 0) {
        for (ssize_t j = 0; j < length; ++j) {
            client->buffer[j] = (char)toupper((unsigned char)client->buffer[j]);
        }
        if (fwrite(client->buffer, 1, (size_t)length, stdout) != (size_t)length ||
            fflush(stdout) == EOF) {
            perror("Вывод");
            return -1;
        }
        if (aio_read(request) == 0) {
            return 0;
        }
        perror("aio_read");
    }

    close(request->aio_fildes);
    client->active = 0;
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "Использование: %s [путь_сокета]\n", argv[0]);
        return 1;
    }

    const char *path = argc == 2 ? argv[1] : "s32";
    struct sockaddr_un address = {0};
    address.sun_family = AF_UNIX;
    if (!path[0] || strlen(path) >= sizeof(address.sun_path)) {
        fputs("Недопустимая длина пути сокета\n", stderr);
        return 1;
    }
    strcpy(address.sun_path, path);

    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    sigaddset(&signals, SIGRTMIN);
    sigaddset(&signals, SIGRTMIN + 1);
    int error = pthread_sigmask(SIG_BLOCK, &signals, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_sigmask: %s\n", strerror(error));
        return 1;
    }

    struct sigaction action = {0};
    action.sa_flags = SA_SIGINFO;
    action.sa_sigaction = queued_signal;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGRTMIN, &action, NULL) == -1 ||
        sigaction(SIGRTMIN + 1, &action, NULL) == -1) {
        perror("sigaction");
        return 1;
    }
    signal(SIGPIPE, SIG_IGN);

    int server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server == -1) {
        perror("socket");
        return 1;
    }
    if (bind(server, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server);
        return 1;
    }

    int failed = 0;
    pthread_t thread;
    if (listen(server, SOMAXCONN) == -1) {
        perror("listen");
        failed = 1;
    } else {
        error = pthread_create(&thread, NULL, accept_clients, &server);
        if (error != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            failed = 1;
        }
    }

    while (!failed) {
        siginfo_t info;
        int sig = sigwaitinfo(&signals, &info);
        if (sig == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("sigwaitinfo");
            failed = 1;
        } else if (sig == SIGINT || sig == SIGTERM) {
            break;
        } else if (sig == SIGRTMIN && info.si_code == SI_QUEUE &&
                   info.si_pid == getpid()) {
            int fd = info.si_value.sival_int;
            if (fd == -1) {
                failed = 1;
            } else {
                add_client(fd);
            }
        } else if (sig == SIGRTMIN + 1 && info.si_code == SI_ASYNCIO) {
            int i = info.si_value.sival_int;
            if (i >= 0 && i < MAX_CLIENTS && clients[i].active) {
                failed = finish_read(i) == -1;
            }
        }
    }

    if (unlink(path) == -1) {
        perror("unlink");
        failed = 1;
    }
    return failed;
}
