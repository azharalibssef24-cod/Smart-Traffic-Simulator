#include <pthread.h>
#include "thread_manager.h"

void run_tasks(void *(*task)(void *), void *const arguments[], size_t count) {
    pthread_t threads[4];
    size_t started = 0;
    /* Current callers schedule at most four directions at a time. */
    while (started < count && started < 4) {
        if (pthread_create(&threads[started], NULL, task, arguments[started]) != 0) break;
        ++started;
    }
    for (size_t i = started; i < count; ++i) task(arguments[i]);
    for (size_t i = 0; i < started; ++i) pthread_join(threads[i], NULL);
}
