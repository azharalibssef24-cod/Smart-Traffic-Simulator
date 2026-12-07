#include <pthread.h>
#include "statistics.h"

static pthread_mutex_t statistics_lock = PTHREAD_MUTEX_INITIALIZER;
static TrafficStatistics totals;

void initializeStatistics(void) {
    pthread_mutex_lock(&statistics_lock);
    totals = (TrafficStatistics){0};
    pthread_mutex_unlock(&statistics_lock);
}

void recordGeneratedVehicle(void) {
    pthread_mutex_lock(&statistics_lock);
    ++totals.generated;
    pthread_mutex_unlock(&statistics_lock);
}

void recordProcessedVehicle(int waiting_time) {
    pthread_mutex_lock(&statistics_lock);
    ++totals.processed;
    totals.waiting_time += waiting_time;
    pthread_mutex_unlock(&statistics_lock);
}

TrafficStatistics readStatistics(void) {
    pthread_mutex_lock(&statistics_lock);
    TrafficStatistics snapshot = totals;
    pthread_mutex_unlock(&statistics_lock);
    return snapshot;
}

double averageWaitingTime(TrafficStatistics statistics) {
    return statistics.processed ? (double)statistics.waiting_time / statistics.processed : 0.0;
}
