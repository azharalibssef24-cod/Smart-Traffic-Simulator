#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H
#define RESOURCE_COUNT 3
void reset_resources(void);
int reserve_crossing(int direction);
void release_crossing(int direction);
void read_resources(int available[RESOURCE_COUNT]);
void evaluate_safety_examples(int *empty_safe, int *contested_safe);
void show_safety_examples(void);
#endif
