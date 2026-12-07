#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "process_manager.h"
#include "resource_manager.h"
#include "statistics.h"
#include "synchronization.h"
#include "thread_manager.h"
#include "traffic_signal.h"
#include "vehicle_generator.h"

typedef struct {
    int direction;
    Vehicle vehicle;
    int crossed;
    int failed;
} Crossing;

static TrafficQueue queues[4];
static TrafficSignal signals[4];
static long pids[4];
static int tick, phase, running, json_output;

static void *cross_vehicle(void *argument) {
    Crossing *crossing = argument;
    int direction = crossing->direction;
    if (!reserve_crossing(direction)) return NULL;
    if (enterIntersection()) {
        crossing->crossed = worker_process(direction, crossing->vehicle.id);
        if (crossing->crossed) {
            dequeue(&queues[direction]);
            recordProcessedVehicle(tick - 1);
        }
        leaveIntersection();
    }
    crossing->failed = !crossing->crossed;
    release_crossing(direction);
    return NULL;
}

static void *update_signals(void *unused) {
    (void)unused;
    if (phase < 4) setNorthSouthGreen(signals);
    else if (phase == 4) setNorthSouthYellow(signals);
    else if (phase == 5 || phase == 11) initializeSignals(signals);
    else if (phase < 10) setEastWestGreen(signals);
    else setEastWestYellow(signals);
    return NULL;
}

static void snapshot(const char *event, const Crossing crossings[4]) {
    int waiting = 0;
    #pragma omp parallel for num_threads(2) reduction(+:waiting)
    for (int i = 0; i < 4; ++i) waiting += queues[i].count;
    TrafficStatistics stats = readStatistics();
    int resources[RESOURCE_COUNT];
    read_resources(resources);
    if (!json_output) {
        static const char *colors[] = {"red", "yellow", "green"};
        printf("\n%s | step %d | crossed %d/%d | waiting %d | average wait %.2f steps\n",
               event, tick, stats.processed, stats.generated, waiting, averageWaitingTime(stats));
        for (int i = 0; i < 4; ++i) {
            printf("  %-5s %-6s queue %2d", direction_name((Direction)i),
                   colors[signals[i].color], queues[i].count);
            if (pids[i]) printf(" | worker PID %ld", pids[i]);
            if (crossings && crossings[i].crossed)
                printf(" | %s #%d crossed", vehicle_type_name(crossings[i].vehicle.type),
                       crossings[i].vehicle.id);
            putchar('\n');
        }
        printf("  Free resources: %d crossing permits, %d left lane, %d right lane\n",
               resources[0], resources[1], resources[2]);
        return;
    }

    printf("{\"event\":\"%s\",\"running\":%s,\"tick\":%d,\"total\":%d,"
           "\"processed\":%d,\"waiting\":%d,\"averageWait\":%.2f,\"queues\":[",
           event, running ? "true" : "false", tick, stats.generated, stats.processed,
           waiting, averageWaitingTime(stats));
    for (int i = 0; i < 4; ++i) printf("%s%d", i ? "," : "", queues[i].count);
    printf("],\"signals\":[");
    for (int i = 0; i < 4; ++i) printf("%s%d", i ? "," : "", signals[i].color);
    printf("],\"pids\":[");
    for (int i = 0; i < 4; ++i) printf("%s%ld", i ? "," : "", pids[i]);
    printf("],\"crossed\":[");
    for (int i = 0; i < 4; ++i)
        printf("%s%d", i ? "," : "", crossings && crossings[i].crossed ? crossings[i].vehicle.id : 0);
    printf("],\"resources\":[%d,%d,%d],\"crossingTypes\":[",
           resources[0], resources[1], resources[2]);
    for (int i = 0; i < 4; ++i)
        printf("%s\"%s\"", i ? "," : "", crossings && crossings[i].crossed
               ? vehicle_type_name(crossings[i].vehicle.type) : "");
    printf("],\"queuePreview\":[");
    for (int i = 0; i < 4; ++i) {
        printf("%s[", i ? "," : "");
        for (int j = 0; j < queues[i].count && j < 5; ++j) {
            Vehicle vehicle = queues[i].vehicles[(queues[i].front + j) % MAX_VEHICLES];
            printf("%s{\"id\":%d,\"type\":\"%s\"}", j ? "," : "",
                   vehicle.id, vehicle_type_name(vehicle.type));
        }
        putchar(']');
    }
    puts("]}");
}

static void error(const char *message) {
    if (json_output) printf("{\"event\":\"error\",\"message\":\"%s\"}\n", message);
    else fprintf(stderr, "%s\n", message);
}

static void stop(void) {
    workers_stop();
    running = 0;
    memset(pids, 0, sizeof(pids));
    initializeSignals(signals);
}

static void step(void) {
    if (!running) {
        snapshot("idle", NULL);
        return;
    }

    ++tick;
    void *signal_arguments[] = {NULL};
    run_tasks(update_signals, signal_arguments, 1);
    Crossing crossings[4] = {{0}};
    void *jobs[4];
    size_t count = 0;
    for (int i = 0; i < 4; ++i) {
        if (!isGreen(signals, (Direction)i) || queues[i].count == 0) continue;
        crossings[i].direction = i;
        crossings[i].vehicle = queues[i].vehicles[queues[i].front];
        jobs[count++] = &crossings[i];
    }
    run_tasks(cross_vehicle, jobs, count);
    for (int i = 0; i < 4; ++i) {
        if (crossings[i].failed) {
            stop();
            error("Worker or synchronization failure");
            return;
        }
    }

    snapshot("step", crossings);
    phase = (phase + 1) % 12;
    TrafficStatistics stats = readStatistics();
    if (stats.processed == stats.generated) {
        stop();
        snapshot("completed", NULL);
    }
}

int run_simulator(const char *executable, int json) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    json_output = json;
    if (initializeSynchronization() != 0) {
        error("Could not initialize crossing semaphore");
        return 1;
    }

    char line[256], extra;
    initializeSignals(signals);
    reset_resources();
    if (!json) puts("Smart Traffic Intersection Simulator\n"
                    "Commands: START count seed, STEP, RUN, STATUS, SAFETY, STOP, QUIT");
    for (;;) {
        if (!json) {
            fputs("traffic> ", stdout);
            fflush(stdout);
        }
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "START ", 6) == 0) {
            int count;
            unsigned seed;
            if (sscanf(line, "START %d %u %c", &count, &seed, &extra) != 2 ||
                count < 1 || count > 4 * MAX_VEHICLES) {
                error("Use START count seed, count 1..200");
                continue;
            }
            stop();
            tick = phase = 0;
            initializeStatistics();
            reset_resources();
            for (int i = 0; i < 4; ++i) initializeQueue(&queues[i]);
            generateVehicles(queues, count, seed);
            if (!workers_start(executable, pids)) {
                stop();
                error("Could not start direction workers");
                continue;
            }
            running = 1;
            setNorthSouthGreen(signals);
            snapshot("started", NULL);
        } else if (strcmp(line, "STEP") == 0) {
            step();
        } else if (strcmp(line, "RUN") == 0) {
            if (!running) snapshot("idle", NULL);
            while (running) step();
        } else if (strcmp(line, "STATUS") == 0) {
            snapshot("status", NULL);
        } else if (strcmp(line, "SAFETY") == 0) {
            if (json) {
                int empty_safe, contested_safe;
                evaluate_safety_examples(&empty_safe, &contested_safe);
                printf("{\"event\":\"safety\",\"emptySafe\":%s,\"contestedSafe\":%s}\n",
                       empty_safe ? "true" : "false", contested_safe ? "true" : "false");
            } else {
                show_safety_examples();
            }
        } else if (strcmp(line, "STOP") == 0) {
            stop();
            snapshot("stopped", NULL);
        } else if (strcmp(line, "QUIT") == 0) {
            break;
        } else {
            error("Unknown command");
        }
    }
    stop();
    destroySynchronization();
    return 0;
}
