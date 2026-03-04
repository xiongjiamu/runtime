#include <stdio.h>
#include <stdlib.h>
#include <acl/acl.h>

#define CHECK_RET(ret)                                         \
    if ((ret) != ACL_SUCCESS) {                                \
        printf("Error at line %d, ret = %d\n", __LINE__, ret); \
        return -1;                                             \
    }

int main()
{
    aclError ret;

    // 初始化 ACL
    CHECK_RET(aclInit(NULL));

    CHECK_RET(aclrtSetDevice(0));

    aclrtStream stream;
    CHECK_RET(aclrtCreateStream(&stream));

    // 准备 Host 数据
    const int count = 4;
    float hostInput[4] = {1.0, 2.0, 3.0, 4.0};
    float hostOutput[4] = {0, 0, 0, 0};

    size_t size = count * sizeof(float);

    // 申请 Device 内存
    void *devInput = NULL;
    void *devOutput = NULL;

    CHECK_RET(aclrtMalloc(&devInput, size, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_RET(aclrtMalloc(&devOutput, size, ACL_MEM_MALLOC_HUGE_FIRST));

    // 拷贝数据到 Device
    CHECK_RET(aclrtMemcpy(devInput, size, hostInput, size, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_RET(aclrtMemcpy(devOutput, size, hostInput, size, ACL_MEMCPY_HOST_TO_DEVICE));

    // 调用 aclrtReduceAsync
    ret = aclrtReduceAsync(devOutput,
        devInput,
        size,
        ACL_RT_MEMCPY_SDMA_AUTOMATIC_SUM,  // 归约类型
        ACL_FLOAT,                         // 数据类型
        stream,
        NULL);
    CHECK_RET(ret);

    // 同步 stream
    CHECK_RET(aclrtSynchronizeStream(stream));

    // 拷回结果
    CHECK_RET(aclrtMemcpy(&hostOutput, size, devOutput, size, ACL_MEMCPY_DEVICE_TO_HOST));

    for (int i = 0; i < count; i++) {
        printf("Reduce SUM result[%d] = %f\n", i, hostOutput[i]);
    }
    /* 预期如下结果
    Reduce SUM result[0] = 2.000000
    Reduce SUM result[1] = 4.000000
    Reduce SUM result[2] = 6.000000
    Reduce SUM result[3] = 8.000000
    */

    // 释放资源
    aclrtFree(devInput);
    aclrtFree(devOutput);
    aclrtDestroyStream(stream);
    aclrtResetDeviceForce(0);
    aclFinalize();

    return 0;
}


