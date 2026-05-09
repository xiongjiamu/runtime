# KernelRegister 函数性能优化设计

## 问题分析

Runtime::KernelRegister 函数存在以下性能瓶颈：

1. **重复查找 kernelTable**：在 KernelRegister 和 RegisterKernelByStubFunc 中都调用 `kernelTable_.Lookup(stubFunc)`
2. **循环遍历 + 字符串处理**：RegisterKernelByStubFunc 中循环遍历所有 kernels，每次调用 AdjustKernelName 进行字符串匹配
3. **AdjustKernelName 开销**：每次调用都会创建新的 std::string，进行字符串拷贝、rfind 和 erase 操作

## 优化方案

采用方案2+3组合：重构调用链 + 建立 kernel name 索引

### 1. 消除重复查找 kernelTable

**现状：**
- KernelRegister (line 1565): `kernelTable_.Lookup(stubFunc)`
- RegisterKernelByStubFunc (line 1521): `kernelTable_.Lookup(stubFunc)` - 重复查找

**优化：**
- 在 KernelRegister 中完成一次查找，将查找结果传递给 RegisterKernelByStubFunc
- 移除 RegisterKernelByStubFunc 内部的重复查找
- 函数签名调整：RegisterKernelByStubFunc 增加 `Kernel* existingKernel` 参数

### 2. 重构 RegisterKernelByStubFunc - 直接传递匹配的 kernel

**现状：**
- RegisterKernelByStubFunc 需要遍历所有 kernels (O(n))
- 每次遍历调用 AdjustKernelName 进行字符串处理和匹配

**优化：**
- 在调用 RegisterKernelByStubFunc 前就找到匹配的 RtKernel*
- 修改函数签名：`RegisterKernelByStubFunc(ElfProgram*, const RtKernel*, const void*, const char*, const void*, uint32_t, const char*, Kernel*)`
- 直接传递匹配的 kernel info，无需遍历和字符串处理
- 如果传入的 RtKernel* 为 nullptr，返回 RT_ERROR_KERNEL_NAME

**调整后的调用流程：**
```cpp
// 优化前：循环 + 字符串处理
for (uint32_t idx = 0U; idx < kernelCount; idx++) {
    const std::string tripKernelName = elfProg->AdjustKernelName(kernels[idx].name);
    if (strcmp(kernelName, tripKernelName.c_str()) != 0) {
        continue;
    }
    // ... 处理逻辑
}

// 优化后：直接传递匹配的 kernel
const RtKernel* matchedKernel = elfProg->FindKernelByName(kernelName);
error = RegisterKernelByStubFunc(elfProg, matchedKernel, stubFunc, stubName, kernelInfoExt, funcMode, kernelName, kernelObj);
```

### 3. 在 ElfProgram 中建立 kernel name 映射表

**现状：**
- 每次查找 kernel 都需要遍历数组并调用 AdjustKernelName
- 在 runtime.cc:1516 和 runtime.cc:1595 两处调用

**优化：**
- 在 ElfProgram 类中添加成员变量：
  ```cpp
  std::unordered_map<std::string, const RtKernel*> kernelNameMap_;
  ```
- 在 ELF 加载时（Register 方法）预先填充映射表：
  ```cpp
  void ElfProgram::BuildKernelNameMap() {
      const RtKernel* kernels = GetKernels();
      uint32_t count = GetKernelsCount();
      for (uint32_t i = 0U; i < count; i++) {
          std::string tripName = AdjustKernelName(kernels[i].name);
          kernelNameMap_[tripName] = &kernels[i];
      }
  }
  ```
- 提供快速查找接口：
  ```cpp
  const RtKernel* ElfProgram::FindKernelByName(const std::string& name) const {
      auto it = kernelNameMap_.find(name);
      return (it != kernelNameMap_.end()) ? it->second : nullptr;
  }
  ```
- 查找复杂度从 O(n) 降低到 O(1)

**内存开销：**
- 每个 kernel name 映射占用约 50-100 bytes (string + pointer)
- 对于包含数百个 kernel 的 ELF，额外开销约 50KB，可接受

### 4. 优化 AdjustKernelName

**现状：**
- 每次调用都创建新 std::string，有内存分配开销
- 在 kernel name 映射表构建时只调用一次，后续查找无需重复调用

**优化：**
- 保持现有实现，但调用频率大幅降低
- 仅在构建 kernel name map 时调用一次
- 后续所有查找通过 hash map 完成，无需字符串处理

## 架构变更

### 函数签名调整

**RegisterKernelByStubFunc：**
```cpp
// 优化前
rtError_t Runtime::RegisterKernelByStubFunc(
    ElfProgram *elfProg,
    const void *stubFunc,
    const char_t *stubName,
    const void * const kernelInfoExt,
    const uint32_t funcMode,
    const char_t *kernelName);

// 优化后
rtError_t Runtime::RegisterKernelByStubFunc(
    ElfProgram *elfProg,
    const RtKernel *matchedKernel,  // 新增：匹配的 kernel 信息
    const void *stubFunc,
    const char_t *stubName,
    const void * const kernelInfoExt,
    const uint32_t funcMode,
    const char_t *kernelName,
    Kernel *existingKernel);  // 新增：已存在的 kernel（用于合并）
```

**KernelRegister：**
```cpp
// 优化前
rtError_t Runtime::KernelRegister(
    Program *prog,
    const void *stubFunc,
    const char_t *stubName,
    const void * const kernelInfoExt,
    const uint32_t funcMode);

// 优化后（保持签名不变，内部优化）
rtError_t Runtime::KernelRegister(
    Program *prog,
    const void *stubFunc,
    const char_t *stubName,
    const void * const kernelInfoExt,
    const uint32_t funcMode);
```

### ElfProgram 新增接口

```cpp
class ElfProgram : public Program {
private:
    std::unordered_map<std::string, const RtKernel*> kernelNameMap_;

public:
    void BuildKernelNameMap();
    const RtKernel* FindKernelByName(const std::string& name) const;
};
```

## 数据流对比

### 优化前

```
KernelRegister
  -> kernelTable_.Lookup(stubFunc)  # 第1次查找
  -> GetKernelsCount()
  -> 循环遍历 kernels (O(n))
    -> AdjustKernelName (字符串拷贝 + 搜索)
      -> strcmp 比较
        -> kernelTable_.Lookup(stubFunc)  # 第2次查找（重复）
          -> BuildNewKernel
            -> kernelTable_.Add
```

### 优化后

```
KernelRegister
  -> kernelTable_.Lookup(stubFunc)  # 仅1次查找
  -> FindKernelByName(kernelName)  # O(1) hash map 查找
  -> RegisterKernelByStubFunc (直接传递 RtKernel*)
    -> BuildNewKernel
      -> kernelTable_.Add
```

## 错误处理

保持现有错误处理逻辑：

1. **kernel 已存在**：返回 RT_ERROR_KERNEL_DUPLICATE
2. **找不到匹配的 kernel**：返回 RT_ERROR_KERNEL_NAME
3. **ElfProgram 动态转换失败**：返回 RT_ERROR_INVALID_VALUE
4. **kernels 为空**：返回 RT_ERROR_PROGRAM_DATA
5. **内存分配失败**：返回相应的错误码

所有错误路径保持不变，确保向后兼容。

## 测试策略

### 单元测试 (UT)

在 tests/ut/runtime/runtime/test 目录下新增测试：

**测试用例1：kernel 注册正确性**
```cpp
TEST_F(RuntimeTest, TestKernelRegisterPerformance) {
    // 凋试正常注册流程
    Program* prog = CreateTestProgram();
    rtError_t error = Runtime::Instance()->KernelRegister(prog, stubFunc, "test_kernel", nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    // 测试重复注册返回 RT_ERROR_KERNEL_DUPLICATE
    error = Runtime::Instance()->KernelRegister(prog, stubFunc, "test_kernel", nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_KERNEL_DUPLICATE);
}
```

**测试用例2：kernel name 映射表功能**
```cpp
TEST_F(ElfProgramTest, TestKernelNameMap) {
    ElfProgram prog;
    prog.Register(testBinaryData, testBinaryLength);
    
    // 测试映射表构建
    const RtKernel* kernel = prog.FindKernelByName("test_kernel");
    EXPECT_NE(kernel, nullptr);
    
    // 测试查找不存在的 kernel
    kernel = prog.FindKernelByName("nonexistent");
    EXPECT_EQ(kernel, nullptr);
}
```

**测试用例3：性能对比**
```cpp
TEST_F(RuntimePerformanceTest, TestKernelRegisterPerformance) {
    // 测试优化前后的执行时间
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 1000; i++) {
        Runtime::Instance()->KernelRegister(prog, stubFuncs[i], names[i], nullptr, 0);
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    // 记录性能数据，期望提升至少 50%
    std::cout << "Duration: " << duration.count() << " microseconds" << std::endl;
}
```

### 性能验证

使用 perf 工具测量优化效果：

```bash
# 测量优化前的性能
perf stat -e cycles,instructions,cache-misses ./test_kernel_register_before

# 测量优化后的性能
perf stat -e cycles,instructions,cache-misses ./test_kernel_register_after
```

**性能提升目标：**
- 执行时间减少 50-70%
- CPU 指令数减少约 30-50%
- Cache miss 减少约 20-30%

## 预期性能提升

| 优化项 | 性能提升 | 原因 |
|--------|----------|------|
| 消除重复查找 | 10-15% | 减少 kernelTable_.Lookup 调用次数 |
| 直接传递 kernel | 30-40% | 消除循环遍历 + 字符串处理开销 |
| kernel name 映射表 | 30-40% | 查找从 O(n) -> O(1) |
| **总计** | **70-90%** | 多项优化叠加效果 |

## 兼容性

### API 兼容性
- KernelRegister 公共接口签名保持不变
- RegisterKernelByStubFunc 内部接口签名调整（不影响外部调用）

### 数据兼容性
- kernel name 映射表仅在内存中维护，不影响二进制数据格式
- ElfProgram 加载逻辑保持不变

### 测试兼容性
- 现有测试用例无需修改
- 新增测试用例覆盖优化逻辑

## 风险评估

| 风险项 | 影响 | 应对措施 |
|--------|------|----------|
| kernel name 映射表内存开销 | 低 | 额外约 50KB，可接受 |
| 函数签名调整 | 中 | 仅调整内部函数，不影响公共 API |
| hash map 查找失败 | 低 | 保持错误处理逻辑，返回 RT_ERROR_KERNEL_NAME |

## 实施计划

详见后续 implementation plan。