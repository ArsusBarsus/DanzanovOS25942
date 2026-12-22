#define _POSIX_C_SOURCE 200809L
#include "common.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static struct sockaddr_un address;
static struct stat bound_socket;
static volatile sig_atomic_t socket_bound;

static int remove_socket(void)
{
    struct stat current;
    if (!socket_bound) {
        return 0;
    }
    if (lstat(address.sun_path, &current) == -1) {
        return errno == ENOENT ? 0 : -1;
    }
    if (S_ISSOCK(current.st_mode) && current.st_dev == bound_socket.st_dev &&
        current.st_ino == bound_socket.st_ino) {
        return unlink(address.sun_path);
    }
    return 0;
}

static void stop_server(int signal_number)
{
    remove_socket();
    _exit(128 + signal_number);
}

static int prepare_signals(sigset_t *stop_signals)
{
    const int signals[] = {SIGHUP, SIGINT, SIGTERM};
    sigemptyset(stop_signals);
    for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); ++i) {
        sigaddset(stop_signals, signals[i]);
    }
    if (sigprocmask(SIG_BLOCK, stop_signals, NULL) == -1) {
        return -1;
    }

    struct sigaction action = {0};
    action.sa_handler = stop_server;
    action.sa_mask = *stop_signals;
    for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); ++i) {
        if (sigaction(signals[i], &action, NULL) == -1) {
            return -1;
        }
    }
    return signal(SIGPIPE, SIG_IGN) == SIG_ERR ? -1 : 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s путь_к_сокету\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (make_socket_address(&address, argv[1]) == -1) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }

    sigset_t stop_signals;
    if (prepare_signals(&stop_signals) == -1) {
        perror("Настройка сигналов");
        return EXIT_FAILURE;
    }
    int listener = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listener == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(listener);
        return EXIT_FAILURE;
    }
    if (lstat(address.sun_path, &bound_socket) == -1) {
        perror("lstat");
        close(listener);
        return EXIT_FAILURE;
    }
    if (!S_ISSOCK(bound_socket.st_mode)) {
        fputs("Путь к сокету изменился после bind\n", stderr);
        close(listener);
        return EXIT_FAILURE;
    }
    socket_bound = 1;

    int result = -1;
    if (listen(listener, SOMAXCONN) == -1) {
        perror("listen");
    } else if (sigprocmask(SIG_UNBLOCK, &stop_signals, NULL) == -1) {
        perror("sigprocmask");
    } else {
        result = serve(listener);
    }

    if (sigprocmask(SIG_BLOCK, &stop_signals, NULL) == -1) {
        perror("sigprocmask");
        result = -1;
    }
    if (remove_socket() == -1) {
        perror("unlink socket");
        result = -1;
    }
    close(listener);
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
