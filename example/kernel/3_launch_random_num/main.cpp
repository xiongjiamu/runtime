#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <acl/acl.h>

#define CHECK_RET(ret)                                         \
    if ((ret) != ACL_SUCCESS) {                                \
        printf("Error at line %d, ret = %d\n", __LINE__, ret); \
        return -1;                                             \
    }

/*
Philox4_32_10支持dropout bitmask生成，随机失活比例dropout
ratio支持bf16、fp16、fp32三种数据类型，硬件按照该比例生成bitmask；
Philox4_32_10支持bf16、fp16、fp32的截断正态分布随机数生成；
Philox4_32_10和MT19937支持bf16、fp16、fp32的正态分布随机数生成；
Philox4_32_10和MT19937支持bf16、fp16、fp32、int32、int64、uint32、uint64的均匀分布随机数生成；
支持均匀分布随机数取值范围的量化，包括浮点数的量化和定点数的量化；
uint32、uint64均匀分布只支持全范围输出；
Philox算法的counter为128bit，需要软件为每个算子分配16Byte的空间，支持存储地址为任意Byte对齐的地址；
*/
typedef uint16_t Float16;
typedef uint16_t BF16;

aclError UniformBF16Async(
    BF16 min, BF16 max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_BF16;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(BF16));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(BF16);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(BF16));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(BF16);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError UniformFloat16Async(
    Float16 min, Float16 max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_FLOAT16;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(Float16));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(Float16);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(Float16));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(Float16);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError UniformFloatAsync(
    float min, float max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_FLOAT;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(float));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(float);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(float));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(float);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError UniformInt32Async(
    int32_t min, int32_t max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_INT32;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(int32_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(int32_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(int32_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(int32_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError UniformInt64Async(
    int64_t min, int64_t max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_INT64;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(int64_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(int64_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(int64_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(int64_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError UniformUint32Async(
    uint32_t min, uint32_t max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_UINT32;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(uint32_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(uint32_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(uint32_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(uint32_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError UniformUint64Async(
    uint64_t min, uint64_t max, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo;
    taskInfo.dataType = ACL_UINT64;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_UNIFORM_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.valueOrAddr, &min, sizeof(uint64_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.size = sizeof(uint64_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.min.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.valueOrAddr, &max, sizeof(uint64_t));
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.size = sizeof(uint64_t);
    taskInfo.randomNumFuncParaInfo.paramInfo.uniformDisInfo.max.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError NormalFloatAsync(
    float mean, float stddev, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo = {};
    taskInfo.dataType = ACL_FLOAT;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_NORMAL_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.valueOrAddr, &mean, sizeof(float));
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.size = sizeof(float);
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.valueOrAddr, &stddev, sizeof(float));
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.size = sizeof(float);
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError NormalFloat16Async(
    Float16 mean, Float16 stddev, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo = {};
    taskInfo.dataType = ACL_FLOAT16;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_NORMAL_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.valueOrAddr, &mean, sizeof(Float16));
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.size = sizeof(Float16);
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.valueOrAddr, &stddev, sizeof(Float16));
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.size = sizeof(Float16);
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}

aclError NormalBF16Async(
    BF16 mean, BF16 stddev, uint64_t seed, uint64_t num, void *counterDevAddr, void *devOutput, aclrtStream stream)
{
    aclrtRandomNumTaskInfo taskInfo = {};
    taskInfo.dataType = ACL_BF16;
    taskInfo.randomNumFuncParaInfo.funcType = ACL_RT_RANDOM_NUM_FUNC_TYPE_NORMAL_DIS;
    taskInfo.randomParaAddr = NULL;
    taskInfo.randomCounterAddr = counterDevAddr;
    taskInfo.randomResultAddr = devOutput;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.valueOrAddr, &mean, sizeof(BF16));
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.size = sizeof(BF16);
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.mean.isAddr = 0;
    memcpy(taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.valueOrAddr, &stddev, sizeof(BF16));
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.size = sizeof(BF16);
    taskInfo.randomNumFuncParaInfo.paramInfo.normalDisInfo.stddev.isAddr = 0;
    memcpy(taskInfo.randomSeed.valueOrAddr, &seed, sizeof(uint64_t));
    taskInfo.randomSeed.size = sizeof(uint64_t);
    taskInfo.randomSeed.isAddr = 0;
    memcpy(taskInfo.randomNum.valueOrAddr, &num, sizeof(uint64_t));
    taskInfo.randomNum.size = sizeof(uint64_t);
    taskInfo.randomNum.isAddr = 0;
    return aclrtRandomNumAsync(&taskInfo, stream, NULL);
}


int main()
{
    aclError ret;

    // 初始化 ACL
    ret = aclInit(NULL);
    CHECK_RET(ret);

    ret = aclrtSetDevice(0);
    CHECK_RET(ret);

    aclrtStream stream;
    ret = aclrtCreateStream(&stream);
    CHECK_RET(ret);

    uint64_t num = 128;
    size_t size = num * sizeof(uint64_t);  // 申请足够大内存
    // 申请 Device 内存
    void *devOutput = NULL;
    ret = aclrtMalloc(&devOutput, size, ACL_MEM_MALLOC_HUGE_FIRST);
    CHECK_RET(ret);
    // 准备 Host 数据
    void *hostOutput = malloc(size);
    // 申请存放随机数状态 counter 的device内存 （要求 16Byte)
    void *counterAddr = NULL;
    ret = aclrtMalloc((void **)&counterAddr, 16, ACL_MEM_MALLOC_HUGE_FIRST);
    CHECK_RET(ret);

    printf("Gen normal distribution random num, data type: float \n");
    float mean = 3.0;
    float stddev = 2.0;    
    CHECK_RET(NormalFloatAsync(mean, stddev, 0, num, counterAddr, devOutput, stream));
    // 同步 stream
    CHECK_RET(aclrtSynchronizeStream(stream));
    // 拷回结果
    CHECK_RET(aclrtMemcpy(hostOutput, size, devOutput, size, ACL_MEMCPY_DEVICE_TO_HOST));
    // 打印前5结果
    float *floatData=(float *)hostOutput;
    for (int i = 0; i < 5; i++) {
        printf("Random result[%d] = %f\n", i, floatData[i]);
    }

    printf("\nGen normal distribution random num, data type: BF16 \n");
    BF16 meanBF16 = 0x3F80;     // bf16(1.0)
    BF16 stddevBF16 = 0x4000;   // bf16(2.0)
    CHECK_RET(NormalBF16Async(meanBF16, stddevBF16, 0, num, counterAddr, devOutput, stream));
    // 同步 stream
    CHECK_RET(aclrtSynchronizeStream(stream));
    // 拷回结果
    CHECK_RET(aclrtMemcpy(hostOutput, size, devOutput, size, ACL_MEMCPY_DEVICE_TO_HOST));
    // 打印前5结果
    BF16 *bf16Data=(BF16 *)hostOutput;
    for (int i = 0; i < 5; i++) {
        printf("Random result[%d] = %d\n", i, bf16Data[i]);
    }

    printf("\nGen uniform distribution random num, data type: FP16 \n");
    Float16 minFP16 = 0x3C00;  // fp16(1.0)
    Float16 maxFP16 = 0x4000;  // fp16(2.0)
    CHECK_RET(UniformFloat16Async(minFP16, maxFP16, 0, num, counterAddr, devOutput, stream));
    // 同步 stream
    CHECK_RET(aclrtSynchronizeStream(stream));
    // 拷回结果
    CHECK_RET(aclrtMemcpy(hostOutput, size, devOutput, size, ACL_MEMCPY_DEVICE_TO_HOST));
    // 打印前5结果
    Float16 *fp16Data=(Float16 *)hostOutput;
    for (int i = 0; i < 5; i++) {
        printf("Random result[%d] = %d\n", i, fp16Data[i]);
    }

    // 释放资源
    free(hostOutput);
    aclrtFree(devOutput);
    aclrtFree(counterAddr);
    aclrtDestroyStream(stream);
    aclrtResetDeviceForce(0);
    aclFinalize();

    return 0;
}
