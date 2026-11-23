#ifndef METRICS_H
#define METRICS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *csv, *pauses;
    bool time_only;
} Report;

typedef struct {
    uint64_t instructions, created, alloc_ns, rc_ns, pause_ns;
    uint64_t *samples;
    size_t count, capacity, peak;
    bool failed;
} Metrics;

uint64_t now_ns(void);
uint64_t peak_rss(void);
void record_pause(Metrics *m, uint64_t duration);
#endif
