本 PR 为 ACL Runtime API 补齐 C++ 模板封装和函数重载接口，提供类型安全的调用方式，参考 CUDA C++ API Routines 设计。

## 主要变更

### 代码实现（395 行）

- **新增头文件**：`include/external/acl/acl_rt_cxx.h`
  - 7 个函数重载接口：简化参数的同步、创建、配置接口
  - 16 个模板封装接口：类型安全的内存分配、拷贝、管理接口
  - 使用 `static inline` 实现，零运行时开销
  - 仅在 C++ 编译环境下生效（`#ifdef __cplusplus`）

- **单元测试**：补充 15 个测试用例
  - 测试文件：`tests/ut/acl/testcase/acl_runtime_unittest.cpp`
  - 覆盖所有新增接口的功能验证

- **构建更新**：`stub/gen_stubapi.py` 脚本适配

### API 文档（2056 行）

- **新增章节**：`docs/03_api_ref/26_C++ API Routines.md`（2053 行）
  - 参考 CUDA C++ API Routines 文档风格
  - 包含 23 个接口详细文档
  - 每个接口提供完整示例代码和最佳实践
  - 说明 C/C++ API 对应关系和类型安全优势

- **文档索引更新**：
  - `docs/03_api_ref/api_ref.md`：添加第 26 章索引
  - `docs/03_api_ref/01_概述.md`：补充 C++ 接口说明和头文件列表

## 新增接口列表

### 函数重载接口（7 个）

| 接口 | 底层 C API | 功能说明 |
|------|-----------|---------|
| `aclrtSynchronizeDevice(timeout)` | `aclrtSynchronizeDeviceWithTimeout` | 设备同步（简化参数） |
| `aclrtSynchronizeStream(stream, timeout)` | `aclrtSynchronizeStreamWithTimeout` | 流同步（简化参数） |
| `aclrtSynchronizeEvent(event, timeout)` | `aclrtSynchronizeEventWithTimeout` | 事件同步（简化参数） |
| `aclrtStreamWaitEvent(stream, event, timeout)` | `aclrtStreamWaitEventWithTimeout` | 流等待事件（简化参数） |
| `aclrtCreateStream(stream, priority, flag)` | `aclrtCreateStreamWithConfig` | 创建流（简化参数） |
| `aclrtCreateEvent(event, flag)` | `aclrtCreateEventExWithFlag` | 创建事件（简化参数） |
| `aclrtSetOpExecuteTimeOut(timeout, actualTimeout)` | `aclrtSetOpExecuteTimeOutV2` | 设置算子超时（简化参数） |

### 模板封装接口（16 个）

**内存分配（3 个）**：
- `aclrtMalloc<T>`：模板化设备内存分配
- `aclrtMallocHost<T>`：模板化主机内存分配
- `aclrtMemAllocManaged<T>`：模板化统一内存分配

**内存拷贝（9 个）**：
- `aclrtMemcpy<T, U>`：模板化内存拷贝
- `aclrtMemcpyAsync<T, U>`：模板化异步内存拷贝
- `aclrtMemcpy2d<T, U>`：模板化 2D 内存拷贝
- `aclrtMemcpy2dAsync<T, U>`：模板化异步 2D 内存拷贝
- `aclrtMemcpyBatch<T, U>`：模板化批量内存拷贝（2 个重载）
- `aclrtMemcpyBatchAsync<T, U>`：模板化异步批量内存拷贝（3 个重载）

**主机内存管理（3 个）**：
- `aclrtHostRegister<T>`：模板化主机内存注册（2 个重载）
- `aclrtHostGetDevicePointer<T>`：模板化获取设备指针
- `aclrtHostUnregister<T>`：模板化主机内存注销

**指针属性（1 个）**：
- `aclrtPointerGetAttributes<T>`：模板化指针属性查询

**统一内存预取（3 个）**：
- `aclrtMemManagedPrefetchAsync<T>`：模板化统一内存异步预取
- `aclrtMemManagedPrefetchBatchAsync<T>`：模板化批量预取（2 个重载）

## 设计优势

1. **类型安全**：模板接口避免 `void*` 类型转换错误，编译器自动检查类型一致性
2. **简化调用**：函数重载减少参数数量，降低使用复杂度
3. **零开销**：`static inline` 函数在编译时展开，无运行时性能开销
4. **向后兼容**：仅在 C++ 编译环境下生效，不影响现有 C 代码
5. **参考 CUDA**：设计风格对齐 CUDA C++ API Routines，便于用户理解

## 变更类型

请选择本次引入的变更类型（勾选对应项）：
- [ ] Bug 修复
- [x] 新功能
- [ ] 代码风格更新（格式化，局部变量）
- [ ] 重构（既不修复错误也不增加功能的代码变动）
- [ ] 构建过程或辅助工具的变动
- [x] 文档内容更新

## 关联的 Issue

Closes #1777
Related #428

## 如何测试

### 编译验证

```bash
# 编译运行时库
bash build.sh

# 运行单元测试
cd tests/ut/acl
./acl_runtime_unittest
```

### 功能验证

使用新增的 C++ 接口进行内存分配和拷贝测试：

```cpp
#include "acl/acl_rt.h"

int main() {
    // 类型安全的内存分配
    int *devPtr = nullptr;
    aclrtMalloc(&devPtr, 1024);  // 编译器检查类型
    
    // 类型安全的内存拷贝
    aclrtMemcpyAsync(devPtr, 1024, hostPtr, 1024, 
                     ACL_MEMCPY_HOST_TO_DEVICE, stream);
    
    return 0;
}
```

## 核对清单

- [x] 我的代码遵循了项目的代码风格
- [x] 我已对代码进行了自测
- [x] 我已更新了相关的文档
- [x] 我在标题中使用了合适的类型标签（如：`feat:`, `fix:`）
- [x] 我已经详细阅读了贡献指南（CONTRIBUTING.md）

## 其他信息

本 PR 参考 CUDA Runtime API 的 C++ API Routines 章节（`group__CUDART__HIGHLEVEL`）设计，为 CANN Runtime 提供类似的 C++ 高层封装接口，提升 C++ 开发者的使用体验。

## 变更统计

- **代码文件**：4 个（+395 行）
- **文档文件**：3 个（+2056 行）
- **总计**：7 个文件，2451 行新增