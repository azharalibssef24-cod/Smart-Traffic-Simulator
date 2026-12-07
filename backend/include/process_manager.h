#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H
int workers_start(const char *executable, long pids[4]);
int worker_process(int direction, int vehicle_id);
void workers_stop(void);
int worker_main(void);
#endif
