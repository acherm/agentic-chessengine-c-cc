#include "timeman.h"

void timeman_init(TimeMan *tm, int time_ms, int inc_ms, int movestogo, int movetime, int depth, bool infinite) {
    tm->start_time = time_now();
    tm->stopped = false;
    tm->nodes = 0;
    tm->infinite = infinite;
    tm->depth_limit = depth > 0 ? depth : MAX_PLY;

    if (infinite || depth > 0) {
        tm->soft_limit = INT64_MAX / 2;
        tm->hard_limit = INT64_MAX / 2;
        return;
    }

    if (movetime > 0) {
        tm->soft_limit = movetime;
        tm->hard_limit = movetime;
        return;
    }

    if (movestogo <= 0) movestogo = 30;

    /* Allocate time */
    int base = time_ms / movestogo + inc_ms * 3 / 4;
    if (base > time_ms - 50) base = time_ms - 50;
    if (base < 1) base = 1;

    tm->soft_limit = base;
    tm->hard_limit = base * 3;
    if (tm->hard_limit > time_ms - 50) tm->hard_limit = time_ms - 50;
    if (tm->hard_limit < 1) tm->hard_limit = 1;
}

bool timeman_should_stop(TimeMan *tm) {
    if (tm->stopped) return true;
    if (tm->infinite) return false;
    if (timeman_elapsed(tm) >= tm->hard_limit) {
        tm->stopped = true;
        return true;
    }
    return false;
}

int64_t timeman_elapsed(TimeMan *tm) {
    return time_now() - tm->start_time;
}
