#include <errno.h>
#include <semaphore.h>
#include "synchronization.h"

static sem_t crossing_slots;

int initializeSynchronization(void) {
    return sem_init(&crossing_slots, 0, 2);
}

int enterIntersection(void) {
    int result;
    do { result = sem_wait(&crossing_slots); }
    while (result < 0 && errno == EINTR);
    return result == 0;
}

void leaveIntersection(void) {
    sem_post(&crossing_slots);
}

void destroySynchronization(void) {
    sem_destroy(&crossing_slots);
}
