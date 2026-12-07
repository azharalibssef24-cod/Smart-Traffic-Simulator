#ifndef STATISTICS_H
#define STATISTICS_H
typedef struct {
    int generated;
    int processed;
    int waiting_time;
} TrafficStatistics;
void initializeStatistics(void);
void recordGeneratedVehicle(void);
void recordProcessedVehicle(int waiting_time);
TrafficStatistics readStatistics(void);
double averageWaitingTime(TrafficStatistics statistics);
#endif
