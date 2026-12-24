#include "common.h"

#include <stdio.h>
#include <unistd.h>

int serve(int listener)
{
    int client = accept_client(listener);
    if (client == -1) {
        perror("accept");
        return -1;
    }

    enum client_input input;
    do {
        input = uppercase_client_input(client);
    } while (input == INPUT_DATA);

    close(client);
    return input == INPUT_EOF ? 0 : -1;
}
