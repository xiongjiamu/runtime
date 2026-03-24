/**
 * Security POC: TOP-5
 * CWE-125: Out-of-bounds Read — TraceServerDataProcess socket dataLength check error
 *
 * Affected file:
 *   src/dfx/trace/atrace/trace_server/utrace_server/trace_server_socket.c
 *
 * VULNERABILITY:
 *   Original check:  traceMsg->dataLength > len
 *   Correct check:   traceMsg->dataLength > len - sizeof(UtraceMsg)
 *
 *   A crafted socket packet can set dataLength = len (satisfies old check) but
 *   the actual payload is 0 bytes, causing memcpy to read past the buffer end.
 *
 * BUILD (to observe crash before fix):
 *   gcc -fsanitize=address -g -o poc_top5_before poc_top5_utrace_socket_oob.c \
 *       -DPOC_BEFORE_FIX
 *   ./poc_top5_before
 *
 * BUILD (to verify fix):
 *   gcc -fsanitize=address -g -o poc_top5_after poc_top5_utrace_socket_oob.c
 *   ./poc_top5_after
 *
 * EXPECTED OUTPUT (before fix):
 *   =================================================================
 *   ==PID==ERROR: AddressSanitizer: heap-buffer-overflow on address ...
 *   READ of size <N> at pc ...
 *   SUMMARY: AddressSanitizer: heap-buffer-overflow
 *
 * EXPECTED OUTPUT (after fix):
 *   [POC-TOP5] TraceServerDataProcess: payload check PASSED, returning safely.
 *   [POC-TOP5] Test PASSED: crafted packet rejected correctly.
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* ---- Minimal reproduction of UtraceMsg layout ---- */
/* TRACE_NAME_LENGTH=32, TIMESTAMP_MAX_LENGTH=29 */
#define TRACE_NAME_LEN   32
#define TIMESTAMP_LEN    29
#define UTRACE_MAGIC     0xB812U
#define UTRACE_VERSION   0x0002U

typedef struct {
    uint16_t magic;
    uint16_t version;
    uint32_t hostPid;
    uint32_t devicePid;
    uint32_t deviceId;
    char     objName[TRACE_NAME_LEN];
    char     eventTime[TIMESTAMP_LEN];
    char     res[5];
    uint8_t  tracerType;
    uint8_t  saveType;
    uint32_t dataLength;
    /* char data[0]; — flexible array, not included in sizeof */
} UtraceMsg;

/* Destination buffer simulating TraceEventMsg */
#define EVENT_BUF_SIZE 256
typedef struct {
    char buf[EVENT_BUF_SIZE];
} TraceEventMsg;

/* ---- Vulnerable version (before fix) ---- */
static int process_vulnerable(char *recvBuf, uint32_t len)
{
    if (len < sizeof(UtraceMsg)) {
        printf("[POC-TOP5] VULNERABLE: packet too short.\n");
        return -1;
    }
    UtraceMsg *traceMsg = (UtraceMsg *)recvBuf;

    if (traceMsg->magic != UTRACE_MAGIC) {
        printf("[POC-TOP5] VULNERABLE: bad magic.\n");
        return -1;
    }

    /* BUG: compares dataLength against full len instead of payload region */
    if ((traceMsg->dataLength == 0) || (traceMsg->dataLength > len)) {
        printf("[POC-TOP5] VULNERABLE: check triggered (dataLength=%u > len=%u): %s\n",
               traceMsg->dataLength, len,
               traceMsg->dataLength > len ? "rejected" : "zero-rejected");
        return -1;
    }

    TraceEventMsg *eventMsg = (TraceEventMsg *)malloc(sizeof(TraceEventMsg) + traceMsg->dataLength);
    if (eventMsg == NULL) return -1;

    printf("[POC-TOP5] VULNERABLE: copying %u bytes from (traceMsg+1), "
           "but actual payload = %u bytes — OOB READ!\n",
           traceMsg->dataLength,
           len > (uint32_t)sizeof(UtraceMsg) ? len - (uint32_t)sizeof(UtraceMsg) : 0U);

    /* memcpy reads dataLength bytes starting at traceMsg+1 (after header).
     * If dataLength > (len - sizeof(UtraceMsg)), reads past end of buffer. */
    memcpy(eventMsg->buf, (char *)(traceMsg + 1), traceMsg->dataLength);

    free(eventMsg);
    return 0;
}

/* ---- Fixed version (after fix) ---- */
static int process_fixed(char *recvBuf, uint32_t len)
{
    if (len < sizeof(UtraceMsg)) {
        printf("[POC-TOP5] FIXED: packet too short.\n");
        return -1;
    }
    UtraceMsg *traceMsg = (UtraceMsg *)recvBuf;

    if (traceMsg->magic != UTRACE_MAGIC) {
        printf("[POC-TOP5] FIXED: bad magic.\n");
        return -1;
    }

    /* FIX: compare against actual payload size (excluding header) */
    uint32_t payloadLen = len - (uint32_t)sizeof(UtraceMsg);
    if ((traceMsg->dataLength == 0) || (traceMsg->dataLength > payloadLen)) {
        printf("[POC-TOP5] TraceServerDataProcess: payload check PASSED, returning safely.\n");
        printf("[POC-TOP5]   dataLength=%u > payloadLen=%u — correctly rejected.\n",
               traceMsg->dataLength, payloadLen);
        return -1;
    }

    TraceEventMsg *eventMsg = (TraceEventMsg *)malloc(sizeof(TraceEventMsg) + traceMsg->dataLength);
    if (eventMsg == NULL) return -1;
    memcpy(eventMsg->buf, (char *)(traceMsg + 1), traceMsg->dataLength);
    free(eventMsg);
    return 0;
}

int main(void)
{
    /*
     * Craft a malicious socket packet:
     *   Allocate exactly sizeof(UtraceMsg) bytes (no payload at all).
     *   Set dataLength = sizeof(UtraceMsg) - 1.
     *
     *   Old check: dataLength(N-1) > len(N) → false → passes check
     *              memcpy reads N-1 bytes starting after header → OOB!
     *   New check: payloadLen = N - N = 0
     *              dataLength(N-1) > 0 → true → correctly rejected
     */
    uint32_t len = (uint32_t)sizeof(UtraceMsg);  /* no payload bytes allocated */

    char *buf = (char *)malloc(len);
    if (buf == NULL) return 1;
    memset(buf, 0, len);

    UtraceMsg *msg = (UtraceMsg *)buf;
    msg->magic      = UTRACE_MAGIC;
    msg->version    = UTRACE_VERSION;
    msg->hostPid    = 9999;
    msg->deviceId   = 0;
    /* dataLength set to len-1: passes old check (len-1 <= len), but payload=0 */
    msg->dataLength = len - 1;

    printf("[POC-TOP5] UtraceMsg size: %zu bytes\n", sizeof(UtraceMsg));
    printf("[POC-TOP5] Crafted packet: len=%u, dataLength=%u, actual_payload=0\n",
           len, msg->dataLength);
    printf("[POC-TOP5] Old check: dataLength(%u) > len(%u) = %s\n",
           msg->dataLength, len,
           msg->dataLength > len ? "true (rejected)" : "false (passes → BUG!)");
    printf("[POC-TOP5] New check: dataLength(%u) > payloadLen(0) = %s\n",
           msg->dataLength,
           msg->dataLength > 0 ? "true (correctly rejected)" : "false");

#ifdef POC_BEFORE_FIX
    printf("\n[POC-TOP5] Running VULNERABLE version — expect ASan heap-buffer-overflow:\n");
    int ret = process_vulnerable(buf, len);
    if (ret == 0) {
        printf("[POC-TOP5] !! OOB read completed without crash (ASan may not be enabled)\n");
    }
#else
    printf("\n[POC-TOP5] Running FIXED version:\n");
    int ret = process_fixed(buf, len);
    if (ret != 0) {
        printf("[POC-TOP5] Test PASSED: crafted packet rejected correctly.\n");
    }
#endif

    free(buf);
    return 0;
}
