#ifndef TIMEMAN_H
#define TIMEMAN_H

#include "types.h"
#include <sys/time.h>

typedef struct {
    int64_t start_time;
    int64_t soft_limit;  /* Ideal time to use */
    int64_t hard_limit;  /* Absolute maximum time */
    bool infinite;
    bool stopped;
    uint64_t nodes;
    int depth_limit;
} TimeMan;

static inline int64_t time_now(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

void timeman_init(TimeMan *tm, int time_ms, int inc_ms, int movestogo, int movetime, int depth, bool infinite);
bool timeman_should_stop(TimeMan *tm);
int64_t timeman_elapsed(TimeMan *tm);

#endif
