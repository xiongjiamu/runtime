/**
 * Security POC: TOP-6
 * CWE-125: Out-of-bounds Read — KtraceDataProcess payload length check error
 *
 * Affected file: src/dfx/trace/atrace/trace_server/ktrace_ts/ktrace_ts.c
 *
 * VULNERABILITY:
 *   Original check:  head->logSize >= len
 *   Correct check:   head->logSize > len - sizeof(TraceInfoHead)
 *
 *   A crafted packet can satisfy (head->logSize < len) but still have
 *   logSize > actual payload bytes, causing memcpy_s to read beyond the
 *   received buffer.
 *
 * BUILD (to observe crash before fix):
 *   gcc -fsanitize=address -g -o poc_top6_before poc_top6_ktrace_oob.c \
 *       -DPOC_BEFORE_FIX
 *   ./poc_top6_before
 *
 * BUILD (to verify fix):
 *   gcc -fsanitize=address -g -o poc_top6_after poc_top6_ktrace_oob.c
 *   ./poc_top6_after
 *
 * EXPECTED OUTPUT (before fix):
 *   =================================================================
 *   ==PID==ERROR: AddressSanitizer: heap-buffer-overflow on address ...
 *   READ of size <N> at pc ...
 *   ...
 *   SUMMARY: AddressSanitizer: heap-buffer-overflow
 *
 * EXPECTED OUTPUT (after fix):
 *   [POC-TOP6] KtraceDataProcess: payload check PASSED, returning safely.
 *   [POC-TOP6] Test PASSED: crafted packet rejected correctly.
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* ---- Minimal reproduction of the affected structs and logic ---- */

typedef struct {
    uint32_t pid;
    uint32_t logSize;
    uint8_t  endFlag;
    uint8_t  reserve[23];
} TraceInfoHead;   /* sizeof = 32 bytes */

/* Destination buffer simulating TraceEventMsg.buf */
#define EVENT_BUF_SIZE 64

typedef struct {
    uint8_t  msgType;
    uint32_t bufLen;
    char     buf[EVENT_BUF_SIZE];
} TraceEventMsg;

/* ---- Vulnerable version (before fix) ---- */
static int process_vulnerable(char *traceInfo, uint32_t len)
{
    if (len < sizeof(TraceInfoHead)) {
        printf("[POC-TOP6] VULNERABLE: packet too short, rejected.\n");
        return -1;
    }
    TraceInfoHead *head = (TraceInfoHead *)traceInfo;

    /* BUG: should compare against (len - sizeof(TraceInfoHead)) */
    if (head->logSize >= len) {
        printf("[POC-TOP6] VULNERABLE: logSize check triggered (logSize=%u >= len=%u)\n",
               head->logSize, len);
        return -1;
    }

    /* Allocate destination buffer */
    TraceEventMsg *eventMsg = (TraceEventMsg *)malloc(sizeof(TraceEventMsg) + head->logSize + 1);
    if (eventMsg == NULL) return -1;

    printf("[POC-TOP6] VULNERABLE: copying %u bytes from payload region of %u-byte packet "
           "(actual payload = %u bytes) — OOB READ!\n",
           head->logSize, len, len - (uint32_t)sizeof(TraceInfoHead));

    /* This memcpy reads head->logSize bytes starting after the header.
     * If logSize > (len - sizeof(TraceInfoHead)), it reads past end of buffer. */
    memcpy(eventMsg->buf, traceInfo + sizeof(TraceInfoHead), head->logSize);

    free(eventMsg);
    return 0;
}

/* ---- Fixed version (after fix) ---- */
static int process_fixed(char *traceInfo, uint32_t len)
{
    if (len < sizeof(TraceInfoHead)) {
        printf("[POC-TOP6] FIXED: packet too short, rejected.\n");
        return -1;
    }
    TraceInfoHead *head = (TraceInfoHead *)traceInfo;

    /* FIX: compare against actual payload size */
    uint32_t payloadLen = len - (uint32_t)sizeof(TraceInfoHead);
    if (head->logSize > payloadLen) {
        printf("[POC-TOP6] KtraceDataProcess: payload check PASSED, returning safely.\n");
        printf("[POC-TOP6]   logSize=%u > payloadLen=%u — correctly rejected.\n",
               head->logSize, payloadLen);
        return -1;
    }

    TraceEventMsg *eventMsg = (TraceEventMsg *)malloc(sizeof(TraceEventMsg) + head->logSize + 1);
    if (eventMsg == NULL) return -1;
    memcpy(eventMsg->buf, traceInfo + sizeof(TraceInfoHead), head->logSize);
    free(eventMsg);
    return 0;
}

int main(void)
{
    /*
     * Craft a malicious packet:
     *   len      = sizeof(TraceInfoHead) + 5  = 37 bytes
     *   logSize  = 35
     *
     *   Old check: 35 >= 37  → false → passes check → memcpy reads 35 bytes
     *              but only 5 bytes of payload exist → OOB read of 30 bytes!
     *   New check: payloadLen = 37-32 = 5
     *              35 > 5    → true  → correctly rejected
     */
    const uint32_t PAYLOAD_ACTUAL = 5;
    uint32_t len = (uint32_t)sizeof(TraceInfoHead) + PAYLOAD_ACTUAL;

    char *buf = (char *)malloc(len);
    if (buf == NULL) return 1;
    memset(buf, 0x41, len);  /* fill with 'A' */

    TraceInfoHead *head = (TraceInfoHead *)buf;
    head->pid     = 1234;
    head->endFlag = 0;
    /* logSize > PAYLOAD_ACTUAL but < len: exploits the off-by-header bug */
    head->logSize = len - 2;  /* 35: passes old check (35 < 37), violates new check (35 > 5) */

    printf("[POC-TOP6] Crafted packet: len=%u, logSize=%u, actual_payload=%u\n",
           len, head->logSize, PAYLOAD_ACTUAL);
    printf("[POC-TOP6] Old check condition: logSize(%u) >= len(%u) = %s\n",
           head->logSize, len, head->logSize >= len ? "true (rejected)" : "false (passes → BUG!)");
    printf("[POC-TOP6] New check condition: logSize(%u) > payloadLen(%u) = %s\n",
           head->logSize, PAYLOAD_ACTUAL,
           head->logSize > PAYLOAD_ACTUAL ? "true (correctly rejected)" : "false");

#ifdef POC_BEFORE_FIX
    printf("\n[POC-TOP6] Running VULNERABLE version — expect ASan heap-buffer-overflow:\n");
    int ret = process_vulnerable(buf, len);
    if (ret == 0) {
        printf("[POC-TOP6] !! OOB read completed without crash (ASan may not be enabled)\n");
    }
#else
    printf("\n[POC-TOP6] Running FIXED version:\n");
    int ret = process_fixed(buf, len);
    if (ret != 0) {
        printf("[POC-TOP6] Test PASSED: crafted packet rejected correctly.\n");
    }
#endif

    free(buf);
    return 0;
}
