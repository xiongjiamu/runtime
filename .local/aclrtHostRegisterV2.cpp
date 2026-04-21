#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include "acl/acl.h"

#define CHECK_LOG(ret, fmt, ...)                     \
    do {                                            \
        if ((ret) != ACL_SUCCESS) {                 \
            printf("[Error] " fmt " failed, ret=%d\n", ##__VA_ARGS__, ret); \
        }                                           \
    } while (0)

const size_t ALIGN_2MB = 2 * 1024 * 1024;
const size_t TEST_SIZE = 10 * 1024 * 1024;

struct InvalidFlagCase {
    uint32_t flag;
    const char *desc;
};

static void RunInvalidFlagCase(const InvalidFlagCase &testCase, int caseIndex)
{
    printf("\n==============================================================\n");
    printf("CASE %d: %s\n", caseIndex, testCase.desc);
    printf("==============================================================\n");

    void *hostPtr = nullptr;
    const int allocRet = posix_memalign(&hostPtr, ALIGN_2MB, TEST_SIZE);
    if (allocRet != 0) {
        printf("[Error] posix_memalign failed.\n");
        return;
    }

    printf("[Input] Ptr : %p\n", hostPtr);
    printf("[Input] Size: %zu\n", TEST_SIZE);
    printf("[Input] Flag: %#x\n", testCase.flag);

    const aclError ret = aclrtHostRegisterV2(hostPtr, TEST_SIZE, testCase.flag);
    if (ret == ACL_ERROR_RT_PARAM_INVALID) {
        printf(">>> Result: SUCCESS\n");
        printf("    Note: Invalid flag is rejected as expected.\n");
    } else {
        printf(">>> Result: FAILED\n");
        printf("    Expected: %d\n", ACL_ERROR_RT_PARAM_INVALID);
        printf("    Actual  : %d\n", ret);
    }

    free(hostPtr);
}

int main()
{
    const InvalidFlagCase cases[] = {
        {0U, "aclrtHostRegisterV2_invalid_flag_01"},
        {0x10U, "aclrtHostRegisterV2_invalid_flag_02"},
        {ACL_HOST_REG_PINNED | 0x10U, "aclrtHostRegisterV2_invalid_flag_03"},
    };

    aclError ret = aclInit(nullptr);
    CHECK_LOG(ret, "aclInit");
    if (ret != ACL_SUCCESS) {
        return 1;
    }

    for (size_t i = 0; i < (sizeof(cases) / sizeof(cases[0])); ++i) {
        RunInvalidFlagCase(cases[i], static_cast<int>(i + 1));
    }

    ret = aclFinalize();
    CHECK_LOG(ret, "aclFinalize");
    return (ret == ACL_SUCCESS) ? 0 : 1;
}
