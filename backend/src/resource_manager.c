#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "resource_manager.h"

/* Two crossing permits and one lane on each side. Each active direction
   first reserves its approach lane, then requests a crossing permit. */
static const int maximum[4][RESOURCE_COUNT] = {
    {1, 1, 0}, {1, 0, 1}, {1, 1, 0}, {1, 0, 1}
};
static const int capacity[RESOURCE_COUNT] = {2, 1, 1};
static pthread_mutex_t resource_lock = PTHREAD_MUTEX_INITIALIZER;
static int free_units[RESOURCE_COUNT];
static int held[4][RESOURCE_COUNT];

static int safe_state(const int available[RESOURCE_COUNT],
                      const int allocation[4][RESOURCE_COUNT]) {
    int work[RESOURCE_COUNT];
    int finished[4] = {0};
    memcpy(work, available, sizeof(work));
    for (int remaining = 4; remaining > 0; --remaining) {
        int candidate = 0;
        for (; candidate < 4; ++candidate) {
            if (finished[candidate]) continue;
            int resource = 0;
            while (resource < RESOURCE_COUNT &&
                   maximum[candidate][resource] - allocation[candidate][resource] <= work[resource])
                ++resource;
            if (resource == RESOURCE_COUNT) break;
        }
        if (candidate == 4) return 0;
        finished[candidate] = 1;
        for (int resource = 0; resource < RESOURCE_COUNT; ++resource)
            work[resource] += allocation[candidate][resource];
    }
    return 1;
}

static int request(int direction, int resource) {
    if (free_units[resource] == 0) return 0;
    --free_units[resource];
    ++held[direction][resource];
    if (safe_state(free_units, held)) return 1;
    ++free_units[resource];
    --held[direction][resource];
    return 0;
}

void reset_resources(void) {
    pthread_mutex_lock(&resource_lock);
    memcpy(free_units, capacity, sizeof(free_units));
    memset(held, 0, sizeof(held));
    pthread_mutex_unlock(&resource_lock);
}

int reserve_crossing(int direction) {
    int lane = direction % 2 == 0 ? 1 : 2;
    pthread_mutex_lock(&resource_lock);
    int granted = request(direction, lane);
    if (granted && !request(direction, 0)) {
        --held[direction][lane];
        ++free_units[lane];
        granted = 0;
    }
    pthread_mutex_unlock(&resource_lock);
    return granted;
}

void release_crossing(int direction) {
    pthread_mutex_lock(&resource_lock);
    for (int resource = 0; resource < RESOURCE_COUNT; ++resource) {
        free_units[resource] += held[direction][resource];
        held[direction][resource] = 0;
    }
    pthread_mutex_unlock(&resource_lock);
}

void read_resources(int available[RESOURCE_COUNT]) {
    pthread_mutex_lock(&resource_lock);
    memcpy(available, free_units, sizeof(free_units));
    pthread_mutex_unlock(&resource_lock);
}

void evaluate_safety_examples(int *empty_safe, int *contested_safe) {
    const int empty[4][RESOURCE_COUNT] = {{0}};
    const int contested[4][RESOURCE_COUNT] = {
        {0, 1, 0}, {1, 0, 0}, {1, 0, 0}, {0, 0, 1}
    };
    const int exhausted[RESOURCE_COUNT] = {0, 0, 0};
    *empty_safe = safe_state(capacity, empty);
    *contested_safe = safe_state(exhausted, contested);
}

void show_safety_examples(void) {
    int empty_safe, contested_safe;
    evaluate_safety_examples(&empty_safe, &contested_safe);
    fprintf(stderr, "Banker: empty intersection %s; contested allocation %s\n",
            empty_safe ? "SAFE" : "UNSAFE", contested_safe ? "SAFE" : "UNSAFE");
}
