#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ipc.h"

int send_vehicle(int request, int reply, int vehicle_id) {
    char message[32], response[32];
    int length = snprintf(message, sizeof(message), "%d\n", vehicle_id);
    ssize_t written;
    do { written = write(request, message, (size_t)length); }
    while (written < 0 && errno == EINTR);
    if (written != length) return 0;

    struct pollfd ready = {reply, POLLIN, 0};
    for (int i = 0; i < (int)sizeof(response) - 1; ++i) {
        int result;
        do { result = poll(&ready, 1, 2000); }
        while (result < 0 && errno == EINTR);
        if (result <= 0 || read(reply, response + i, 1) != 1) return 0;
        if (response[i] == '\n') {
            response[i] = '\0';
            return atoi(response) == vehicle_id;
        }
    }
    return 0;
}
