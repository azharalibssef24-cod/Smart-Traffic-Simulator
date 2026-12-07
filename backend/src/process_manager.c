#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ipc.h"
#include "process_manager.h"

static int requests[4], replies[4], active;
static pid_t children[4];

int worker_main(void) {
    int id;
    while (scanf("%d", &id) == 1) {
        if (printf("%d\n", id) < 0 || fflush(stdout) == EOF) return 1;
    }
    return ferror(stdin) ? 1 : 0;
}

void workers_stop(void) {
    for (int i = 0; i < active; ++i) {
        close(requests[i]);
        close(replies[i]);
    }
    for (int i = 0; i < active; ++i) {
        /* Each child is private to this controller. SIGTERM also handles
           an unresponsive worker after an IPC failure. */
        kill(children[i], SIGTERM);
        while (waitpid(children[i], NULL, 0) == -1 && errno == EINTR) {}
    }
    active = 0;
}

int workers_start(const char *executable, long pids[4]) {
    signal(SIGPIPE, SIG_IGN);
    for (int i = 0; i < 4; ++i) {
        int input[2], output[2];
        if (pipe(input) < 0) goto fail;
        if (pipe(output) < 0) {
            close(input[0]);
            close(input[1]);
            goto fail;
        }
        pid_t child = fork();
        if (child == 0) {
            for (int j = 0; j < active; ++j) {
                close(requests[j]);
                close(replies[j]);
            }
            if (dup2(input[0], STDIN_FILENO) < 0 ||
                dup2(output[1], STDOUT_FILENO) < 0) _exit(126);
            close(input[0]);
            close(input[1]);
            close(output[0]);
            close(output[1]);
            execl(executable, executable, "--worker", (char *)NULL);
            _exit(127);
        }
        close(input[0]);
        close(output[1]);
        if (child < 0) {
            close(input[1]);
            close(output[0]);
            goto fail;
        }
        requests[i] = input[1];
        replies[i] = output[0];
        children[i] = child;
        pids[i] = (long)child;
        ++active;
        if (!send_vehicle(requests[i], replies[i], 0)) goto fail;
    }
    return 1;
fail:
    workers_stop();
    return 0;
}

int worker_process(int direction, int vehicle_id) {
    return send_vehicle(requests[direction], replies[direction], vehicle_id);
}
