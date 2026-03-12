/*
 * rt_smoke_test.c — Minimal runtime smoke test for stream refactoring validation
 * Tests: init, device, stream create/destroy, malloc/free, memcpy, sync
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Use ACL public API */
extern int aclInit(const char *);
extern void aclFinalize();
extern int aclrtSetDevice(int);
extern int aclrtResetDevice(int);
extern int aclrtCreateStream(void **);
extern int aclrtDestroyStream(void *);
extern int aclrtSynchronizeStream(void *);
extern int aclrtMalloc(void **, size_t, int);
extern void aclrtFree(void *);
extern int aclrtMemcpy(void *, size_t, const void *, size_t, int);
extern int aclrtCreateEvent(void **);
extern int aclrtDestroyEvent(void *);
extern int aclrtRecordEvent(void *, void *);
extern int aclrtSynchronizeEvent(void *);

#define ACL_MEMCPY_HOST_TO_DEVICE 1
#define ACL_MEMCPY_DEVICE_TO_HOST 2
#define ACL_MEM_MALLOC_HUGE_FIRST 0

static int pass = 0, fail = 0;

#define TEST(call, desc) do { \
    int rc = (call); \
    if (rc == 0) { printf("  [PASS] %s\n", desc); pass++; } \
    else { printf("  [FAIL] %s (rc=%d/0x%x)\n", desc, rc, rc); fail++; } \
    fflush(stdout); \
} while(0)

int main(void) {
    printf("=== Runtime Smoke Test (Stream Refactoring) ===\n\n");

    /* Phase 1: Init */
    printf("--- Phase 1: Init ---\n");
    TEST(aclInit(NULL), "aclInit");
    TEST(aclrtSetDevice(0), "aclrtSetDevice(0)");

    /* Phase 2: Stream lifecycle */
    printf("\n--- Phase 2: Stream ---\n");
    void *stream1 = NULL, *stream2 = NULL;
    TEST(aclrtCreateStream(&stream1), "aclrtCreateStream(&stream1)");
    TEST(aclrtCreateStream(&stream2), "aclrtCreateStream(&stream2)");
    TEST(aclrtSynchronizeStream(stream1), "aclrtSynchronizeStream(stream1)");

    /* Phase 3: Memory */
    printf("\n--- Phase 3: Memory ---\n");
    void *devBuf = NULL;
    size_t sz = 4096;
    float *hostSrc = (float *)malloc(sz);
    float *hostDst = (float *)calloc(1, sz);
    for (int i = 0; i < (int)(sz / sizeof(float)); i++) hostSrc[i] = (float)i * 1.5f;

    TEST(aclrtMalloc(&devBuf, sz, ACL_MEM_MALLOC_HUGE_FIRST), "aclrtMalloc");
    TEST(aclrtMemcpy(devBuf, sz, hostSrc, sz, ACL_MEMCPY_HOST_TO_DEVICE), "aclrtMemcpy H2D");
    TEST(aclrtMemcpy(hostDst, sz, devBuf, sz, ACL_MEMCPY_DEVICE_TO_HOST), "aclrtMemcpy D2H");

    /* Verify roundtrip */
    int match = (memcmp(hostSrc, hostDst, sz) == 0);
    if (match) { printf("  [PASS] H2D->D2H data roundtrip\n"); pass++; }
    else { printf("  [FAIL] H2D->D2H data mismatch\n"); fail++; }

    /* Phase 4: Events */
    printf("\n--- Phase 4: Events ---\n");
    void *event = NULL;
    TEST(aclrtCreateEvent(&event), "aclrtCreateEvent");
    TEST(aclrtRecordEvent(event, stream1), "aclrtRecordEvent(stream1)");
    TEST(aclrtSynchronizeEvent(event), "aclrtSynchronizeEvent");
    TEST(aclrtDestroyEvent(event), "aclrtDestroyEvent");

    /* Phase 5: Cleanup */
    printf("\n--- Phase 5: Cleanup ---\n");
    aclrtFree(devBuf);
    free(hostSrc);
    free(hostDst);
    TEST(aclrtDestroyStream(stream2), "aclrtDestroyStream(stream2)");
    TEST(aclrtDestroyStream(stream1), "aclrtDestroyStream(stream1)");
    TEST(aclrtResetDevice(0), "aclrtResetDevice(0)");
    aclFinalize();

    printf("\n=== Results: %d PASS, %d FAIL ===\n", pass, fail);
    return fail > 0 ? 1 : 0;
}
