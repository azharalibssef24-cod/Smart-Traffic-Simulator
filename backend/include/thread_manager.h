#ifndef THREAD_MANAGER_H
#define THREAD_MANAGER_H
#include <stddef.h>
void run_tasks(void *(*task)(void *), void *const arguments[], size_t count);
#endif
