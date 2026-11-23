#include "memory.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>

uint64_t now_ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &t)) {
        perror("clock_gettime");
        exit(1);
    }
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

void record_pause(Metrics *m, uint64_t duration) {
    if (m->failed)
        return;
    if (m->count == m->capacity) {
        size_t n = m->capacity ? 2 * m->capacity : 256;
        if (n <= m->capacity || n > SIZE_MAX / sizeof(uint64_t)) {
            m->failed = true;
            return;
        }
        uint64_t *buf = realloc(m->samples, n * sizeof *buf);
        if (!buf) {
            m->failed = true;
            return;
        }
        m->capacity = n;
        m->samples = buf;
    }
    m->samples[m->count++] = duration;
    m->pause_ns += duration;
}

static int compare(const void *l, const void *r) {
    uint64_t a = *(const uint64_t *)l, b = *(const uint64_t *)r;
    return (a > b) - (a < b);
}

static uint64_t percentile(const Metrics *m, unsigned p) {
    if (!m->count)
        return 0;
    return m->samples[(m->count * p - 1) / 100];
}

static bool histogram(const char *path, const Metrics *m) {
    FILE *f = fopen(path, "w");
    if (!f) {
        perror(path);
        return false;
    }
    fprintf(f, "ns,count\n");
    for (size_t i = 0; i < m->count;) {
        size_t j = i + 1;
        while (j < m->count && m->samples[j] == m->samples[i])
            j++;
        fprintf(f, "%" PRIu64 ",%zu\n", m->samples[i], j - i);
        i = j;
    }
    bool ok = !ferror(f);
    return fclose(f) == 0 && ok;
}

uint64_t peak_rss(void) {
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage))
        return 0;
#ifdef __APPLE__
    return (uint64_t)usage.ru_maxrss;
#else
    return (uint64_t)usage.ru_maxrss * 1024;
#endif
}

bool export_metrics(Heap *h, Report report, uint64_t elapsed, bool ok) {
    Metrics *m = h->metrics;
    if (m->failed) {
        fprintf(stderr, "cannot save pause samples\n");
        return false;
    }
    uint64_t rss = peak_rss();
    size_t n = m->count;
    if (n)
        qsort(m->samples, n, sizeof *m->samples, compare);
    double median = n ? 0.5 * m->samples[(n - 1) / 2] + 0.5 * m->samples[n / 2] : 0;
    bool tracing = h->gc->collect != NULL;
    size_t reserved = h->capacity * sizeof(Object) * (h->gc->semispaces ? 2 : 1);
    FILE *f = fopen(report.csv, "w");
    if (!f) {
        perror(report.csv);
        return false;
    }
    fprintf(f, "gc,status,total_ns,memory_ns,alloc_ns,rc_update_ns,stw_ns,cascade_ns,"
               "collections,cascades,created,freed,used_bytes,reserved_bytes,peak_heap_bytes,"
               "peak_rss_bytes,object_bytes,instructions,ips,pause_count,mean_ns,median_ns,"
               "p95_ns,p99_ns,max_ns\n");
    fprintf(f, "%s,%s,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",",
            h->gc->name, ok ? "ok" : "error", elapsed, m->alloc_ns + m->rc_ns + m->pause_ns,
            m->alloc_ns, m->rc_ns, tracing ? m->pause_ns : 0, tracing ? 0 : m->pause_ns);
    fprintf(f, "%zu,%zu,%" PRIu64 ",%" PRIu64 ",%zu,%zu,%zu,%" PRIu64 ",%zu,", tracing ? n : 0,
            tracing ? 0 : n, m->created, m->created - h->used, h->used * sizeof(Object), reserved,
            m->peak * sizeof(Object), rss, sizeof(Object));
    fprintf(f, "%" PRIu64 ",%.3f,%zu,%.3f,%.1f,%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
            m->instructions, elapsed ? 1e9 * m->instructions / elapsed : 0, n,
            n ? (double)m->pause_ns / n : 0, median, percentile(m, 95), percentile(m, 99),
            percentile(m, 100));
    bool written = !ferror(f);
    if (fclose(f) || !written)
        return false;
    return !report.pauses || histogram(report.pauses, m);
}
