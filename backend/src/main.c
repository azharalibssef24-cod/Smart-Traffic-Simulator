#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "process_manager.h"

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--worker") == 0) return worker_main();
    if (argc == 2 && strcmp(argv[1], "--json") == 0) return run_simulator(argv[0], 1);
    if (argc != 1) {
        fprintf(stderr, "Usage: %s [--json]\n", argv[0]);
        return 2;
    }
    return run_simulator(argv[0], 0);
}
