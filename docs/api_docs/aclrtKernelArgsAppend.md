# aclrtKernelArgsAppend

## 产品支持情况


| 产品 | 是否支持 |
| --- | --- |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 功能说明

调用本接口将用户设置的参数值追加拷贝到argsHandle指向的参数数据区域。若参数列表中有多个参数，则需按顺序追加参数。

如果要更新参数值，可调用[aclrtKernelArgsParaUpdate](aclrtKernelArgsParaUpdate.md)接口进行更新。

## 函数原型

```
aclError aclrtKernelArgsAppend(aclrtArgsHandle argsHandle, void *param, size_t paramSize, aclrtParamHandle *paramHandle)
```

## 参数说明


| 参数名 | 输入/输出 | 说明 |
| --- | --- | --- |
| argsHandle | 输入 | 参数列表句柄。 |
| param | 输入 | 待追加参数值的内存地址。<br>此处为Host内存地址。 |
| paramSize | 输入 | 内存大小，单位Byte。 |
| paramHandle | 输出 | 参数句柄。 |

## 返回值说明

返回0表示成功，返回其他值表示失败，请参见[aclError](aclError.md)。

## 调用示例

### 示例 1：追加 Device 指针类型参数

核函数的输入/输出参数通常为 `GM_ADDR` 类型（即 Device 内存地址指针）。追加此类参数时，`param` 传入**指针变量的地址**（即 `&devPtr`），`paramSize` 为 `sizeof(uintptr_t)`：

```cpp
#include "acl/acl.h"

// 假设核函数签名为：
// extern "C" __global__ __aicore__ void add_custom(GM_ADDR x, GM_ADDR y, GM_ADDR z)
// 已通过 aclrtMalloc 申请 Device 内存
void *xDevice, *yDevice, *zDevice;
// ... aclrtMalloc ...

aclrtArgsHandle argsHandle = nullptr;
aclrtParamHandle p1, p2, p3;
aclrtKernelArgsInit(funcHandle, &argsHandle);

// 按核函数参数顺序依次追加
// param 传入 (void**)&xDevice —— 即指针变量 xDevice 的地址
// paramSize 为 sizeof(uintptr_t) —— 即一个指针的大小（8 字节）
aclrtKernelArgsAppend(argsHandle, (void **)&xDevice, sizeof(uintptr_t), &p1);
aclrtKernelArgsAppend(argsHandle, (void **)&yDevice, sizeof(uintptr_t), &p2);
aclrtKernelArgsAppend(argsHandle, (void **)&zDevice, sizeof(uintptr_t), &p3);

aclrtKernelArgsFinalize(argsHandle);
```

### 示例 2：追加标量类型参数

若核函数包含标量参数（如 `int32_t`），`param` 传入**标量变量的地址**，`paramSize` 为该标量的 `sizeof`：

```cpp
// 假设核函数签名为：
// extern "C" __global__ __aicore__ void my_kernel(GM_ADDR x, int32_t length)

int32_t length = 1024;
aclrtParamHandle pLen;
// param 传入 &length —— 即标量变量的地址
// paramSize 为 sizeof(int32_t) —— 即 4 字节
aclrtKernelArgsAppend(argsHandle, (void *)&length, sizeof(int32_t), &pLen);
```

### 传参规则总结

| 核函数参数类型 | param 传入 | paramSize | 说明 |
|--------------|-----------|-----------|------|
| `GM_ADDR`（Device 指针） | `(void **)&devPtr` | `sizeof(uintptr_t)` | 传指针变量的地址，Runtime 内部读取指针值 |
| `int32_t` / `uint32_t` 等标量 | `(void *)&value` | `sizeof(int32_t)` 等 | 传标量变量的地址，Runtime 内部拷贝值 |
| placeholder | 使用 [aclrtKernelArgsAppendPlaceHolder](aclrtKernelArgsAppendPlaceHolder.md) | — | 占位后通过 `aclrtKernelArgsGetPlaceHolderBuffer` 获取地址 |

> 完整的端到端示例请参见 [example/kernel/0_launch_kernel](../../example/kernel/0_launch_kernel/)。

