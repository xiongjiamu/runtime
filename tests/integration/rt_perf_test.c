/**
 * rt_perf_test.c — Performance benchmark for CANN runtime stream operations
 *
 * Measures latency of key stream operations on 910B hardware.
 * Used to verify zero performance regression after refactoring.
 *
 * Compile on remote (aarch64):
 *   gcc -O2 -o rt_perf_test rt_perf_test.c \
 *       -I$CANN/include -L$CANN/lib64 -L$DRV -L$DRV/driver -L$DRV/common \
 *       -lascendcl -Wl,--allow-shlib-undefined -lm
 *
 * Run:
 *   export LD_LIBRARY_PATH=$OVERRIDE:$CANN/lib64:$CANN/aarch64-linux/lib64:$DRV:$DRV/driver:$DRV/common
 *   ./rt_perf_test
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "acl/acl.h"

/* ── Timing helpers ────────────────────────────────────────────────────── */

static inline double now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3;
}

typedef struct {
    double *samples;
    int count;
    double mean;
    double stddev;
    double min;
    double max;
    double p50;
    double p95;
} Stats;

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

static Stats compute_stats(double *samples, int n) {
    Stats s;
    s.samples = samples;
    s.count = n;

    qsort(samples, n, sizeof(double), cmp_double);

    s.min = samples[0];
    s.max = samples[n - 1];
    s.p50 = samples[n / 2];
    s.p95 = samples[(int)(n * 0.95)];

    double sum = 0;
    for (int i = 0; i < n; i++) sum += samples[i];
    s.mean = sum / n;

    double var = 0;
    for (int i = 0; i < n; i++) var += (samples[i] - s.mean) * (samples[i] - s.mean);
    s.stddev = sqrt(var / n);

    return s;
}

static void print_stats(const char *label, Stats *s, const char *unit) {
    printf("  %-30s  mean=%8.1f %s  std=%7.1f  min=%8.1f  p50=%8.1f  p95=%8.1f  max=%8.1f  (n=%d)\n",
           label, s->mean, unit, s->stddev, s->min, s->p50, s->p95, s->max, s->count);
}

/* ── Check macro ───────────────────────────────────────────────────────── */

#define CHECK(call)                                                        \
    do {                                                                   \
        aclError _e = (call);                                              \
        if (_e != 0) {                                                     \
            fprintf(stderr, "FAIL: %s returned %d at %s:%d\n",            \
                    #call, _e, __FILE__, __LINE__);                        \
            exit(1);                                                       \
        }                                                                  \
    } while (0)

/* ── Benchmark parameters ──────────────────────────────────────────────── */

#define WARMUP_ITERS   10
#define BENCH_ITERS    100
#define MEMCPY_SIZE_SMALL   (64 * 1024)        /* 64 KB */
#define MEMCPY_SIZE_MEDIUM  (1 * 1024 * 1024)  /* 1 MB */
#define MEMCPY_SIZE_LARGE   (16 * 1024 * 1024) /* 16 MB */

/* ── Benchmarks ────────────────────────────────────────────────────────── */

static void bench_stream_create_destroy(void) {
    printf("\n[1] Stream Create + Destroy\n");
    double samples[BENCH_ITERS];

    /* warmup */
    for (int i = 0; i < WARMUP_ITERS; i++) {
        aclrtStream s;
        CHECK(aclrtCreateStream(&s));
        CHECK(aclrtDestroyStream(s));
    }

    for (int i = 0; i < BENCH_ITERS; i++) {
        aclrtStream s;
        double t0 = now_us();
        CHECK(aclrtCreateStream(&s));
        CHECK(aclrtDestroyStream(s));
        samples[i] = now_us() - t0;
    }

    Stats st = compute_stats(samples, BENCH_ITERS);
    print_stats("create+destroy", &st, "us");
}

static void bench_empty_sync(aclrtStream stream) {
    printf("\n[2] Empty Sync (scheduling overhead)\n");
    double samples[BENCH_ITERS];

    /* warmup */
    for (int i = 0; i < WARMUP_ITERS; i++) {
        CHECK(aclrtSynchronizeStream(stream));
    }

    for (int i = 0; i < BENCH_ITERS; i++) {
        double t0 = now_us();
        CHECK(aclrtSynchronizeStream(stream));
        samples[i] = now_us() - t0;
    }

    Stats st = compute_stats(samples, BENCH_ITERS);
    print_stats("empty sync", &st, "us");
}

static void bench_memcpy_sync(aclrtStream stream, size_t size, const char *label) {
    printf("\n[3] Memcpy H2D + Sync (%s)\n", label);

    void *hostBuf = malloc(size);
    void *devBuf = NULL;
    CHECK(aclrtMalloc(&devBuf, size, ACL_MEM_MALLOC_HUGE_FIRST));
    memset(hostBuf, 0xAB, size);

    double samples[BENCH_ITERS];

    /* warmup */
    for (int i = 0; i < WARMUP_ITERS; i++) {
        CHECK(aclrtMemcpyAsync(devBuf, size, hostBuf, size, ACL_MEMCPY_HOST_TO_DEVICE, stream));
        CHECK(aclrtSynchronizeStream(stream));
    }

    for (int i = 0; i < BENCH_ITERS; i++) {
        double t0 = now_us();
        CHECK(aclrtMemcpyAsync(devBuf, size, hostBuf, size, ACL_MEMCPY_HOST_TO_DEVICE, stream));
        CHECK(aclrtSynchronizeStream(stream));
        samples[i] = now_us() - t0;
    }

    Stats st = compute_stats(samples, BENCH_ITERS);
    print_stats(label, &st, "us");

    double bw = (double)size / (st.mean / 1e6) / (1024 * 1024 * 1024);
    printf("  %-30s  throughput=%.2f GB/s\n", "", bw);

    CHECK(aclrtFree(devBuf));
    free(hostBuf);
}

static void bench_memcpy_roundtrip(aclrtStream stream) {
    printf("\n[4] Memcpy Roundtrip H2D+D2H + Sync (1MB)\n");

    size_t size = MEMCPY_SIZE_MEDIUM;
    void *hostSrc = malloc(size);
    void *hostDst = malloc(size);
    void *devBuf = NULL;
    CHECK(aclrtMalloc(&devBuf, size, ACL_MEM_MALLOC_HUGE_FIRST));
    memset(hostSrc, 0xCD, size);

    double samples[BENCH_ITERS];

    /* warmup */
    for (int i = 0; i < WARMUP_ITERS; i++) {
        CHECK(aclrtMemcpyAsync(devBuf, size, hostSrc, size, ACL_MEMCPY_HOST_TO_DEVICE, stream));
        CHECK(aclrtMemcpyAsync(hostDst, size, devBuf, size, ACL_MEMCPY_DEVICE_TO_HOST, stream));
        CHECK(aclrtSynchronizeStream(stream));
    }

    for (int i = 0; i < BENCH_ITERS; i++) {
        double t0 = now_us();
        CHECK(aclrtMemcpyAsync(devBuf, size, hostSrc, size, ACL_MEMCPY_HOST_TO_DEVICE, stream));
        CHECK(aclrtMemcpyAsync(hostDst, size, devBuf, size, ACL_MEMCPY_DEVICE_TO_HOST, stream));
        CHECK(aclrtSynchronizeStream(stream));
        samples[i] = now_us() - t0;
    }

    Stats st = compute_stats(samples, BENCH_ITERS);
    print_stats("H2D+D2H roundtrip 1MB", &st, "us");

    CHECK(aclrtFree(devBuf));
    free(hostDst);
    free(hostSrc);
}

static void bench_event_record_sync(aclrtStream stream) {
    printf("\n[5] Event Record + Sync\n");

    double samples[BENCH_ITERS];

    /* warmup */
    for (int i = 0; i < WARMUP_ITERS; i++) {
        aclrtEvent evt;
        CHECK(aclrtCreateEvent(&evt));
        CHECK(aclrtRecordEvent(evt, stream));
        CHECK(aclrtSynchronizeEvent(evt));
        CHECK(aclrtDestroyEvent(evt));
    }

    for (int i = 0; i < BENCH_ITERS; i++) {
        aclrtEvent evt;
        CHECK(aclrtCreateEvent(&evt));
        double t0 = now_us();
        CHECK(aclrtRecordEvent(evt, stream));
        CHECK(aclrtSynchronizeEvent(evt));
        samples[i] = now_us() - t0;
        CHECK(aclrtDestroyEvent(evt));
    }

    Stats st = compute_stats(samples, BENCH_ITERS);
    print_stats("event record+sync", &st, "us");
}

static void bench_multi_stream_sync(void) {
    printf("\n[6] Multi-Stream Create + Memcpy + Sync + Destroy (4 streams)\n");

    const int NSTREAMS = 4;
    size_t size = MEMCPY_SIZE_MEDIUM;
    double samples[BENCH_ITERS];

    /* warmup */
    for (int w = 0; w < WARMUP_ITERS / 2; w++) {
        aclrtStream streams[NSTREAMS];
        void *devBufs[NSTREAMS];
        void *hostBuf = malloc(size);
        memset(hostBuf, 0, size);

        for (int i = 0; i < NSTREAMS; i++) {
            CHECK(aclrtCreateStream(&streams[i]));
            CHECK(aclrtMalloc(&devBufs[i], size, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK(aclrtMemcpyAsync(devBufs[i], size, hostBuf, size, ACL_MEMCPY_HOST_TO_DEVICE, streams[i]));
        }
        for (int i = 0; i < NSTREAMS; i++) {
            CHECK(aclrtSynchronizeStream(streams[i]));
            CHECK(aclrtFree(devBufs[i]));
            CHECK(aclrtDestroyStream(streams[i]));
        }
        free(hostBuf);
    }

    for (int iter = 0; iter < BENCH_ITERS; iter++) {
        void *hostBuf = malloc(size);
        memset(hostBuf, 0, size);

        double t0 = now_us();

        aclrtStream streams[NSTREAMS];
        void *devBufs[NSTREAMS];
        for (int i = 0; i < NSTREAMS; i++) {
            CHECK(aclrtCreateStream(&streams[i]));
            CHECK(aclrtMalloc(&devBufs[i], size, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK(aclrtMemcpyAsync(devBufs[i], size, hostBuf, size, ACL_MEMCPY_HOST_TO_DEVICE, streams[i]));
        }
        for (int i = 0; i < NSTREAMS; i++) {
            CHECK(aclrtSynchronizeStream(streams[i]));
            CHECK(aclrtFree(devBufs[i]));
            CHECK(aclrtDestroyStream(streams[i]));
        }

        samples[iter] = now_us() - t0;
        free(hostBuf);
    }

    Stats st = compute_stats(samples, BENCH_ITERS);
    print_stats("4-stream lifecycle", &st, "us");
}

/* ── Main ──────────────────────────────────────────────────────────────── */

int main(void) {
    printf("=== CANN Runtime Performance Benchmark ===\n");
    printf("Iterations: %d (warmup: %d)\n", BENCH_ITERS, WARMUP_ITERS);

    CHECK(aclInit(NULL));
    CHECK(aclrtSetDevice(0));

    aclrtStream stream;
    CHECK(aclrtCreateStream(&stream));

    bench_stream_create_destroy();
    bench_empty_sync(stream);
    bench_memcpy_sync(stream, MEMCPY_SIZE_SMALL, "H2D 64KB");
    bench_memcpy_sync(stream, MEMCPY_SIZE_MEDIUM, "H2D 1MB");
    bench_memcpy_sync(stream, MEMCPY_SIZE_LARGE, "H2D 16MB");
    bench_memcpy_roundtrip(stream);
    bench_event_record_sync(stream);
    bench_multi_stream_sync();

    CHECK(aclrtDestroyStream(stream));
    CHECK(aclrtResetDevice(0));
    aclFinalize();

    printf("\n=== Done ===\n");
    return 0;
}
