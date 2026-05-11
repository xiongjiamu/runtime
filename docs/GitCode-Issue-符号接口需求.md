# GitCode Issue: 对标 CUDA Runtime API 符号接口

## Issue 信息

| 字段 | 值 |
|------|-----|
| **Title** | [Requirement]: 对标 CUDA Runtime API 符号接口 |
| **Labels** | requirement |

---

## Background

当前 CANN Runtime 缺少对标 CUDA 的符号接口，用户无法查询/操作设备端全局变量。

**功能缺口**：

| CUDA 接口 | Ascend 接口 | 状态 |
|----------|------------|------|
| __cudaRegisterVar | rtRegisterVariable | ❌ 新增 |
| cudaGetSymbolAddress | aclrtGetSymbolAddress | ❌ 新增 |
| cudaGetSymbolSize | aclrtGetSymbolSize | ❌ 新增 |
| cudaMemcpyFromSymbol | aclrtMemcpyFromSymbol | ❌ 新增 |
| cudaMemcpyFromSymbolAsync | aclrtMemcpyFromSymbolAsync | ❌ 新增 |
| cudaMemcpyToSymbol | aclrtMemcpyToSymbol | ❌ 新增 |
| cudaMemcpyToSymbolAsync | aclrtMemcpyToSymbolAsync | ❌ 新增 |

---

## Scope

**适用场景**：
- 异构编译&单体程序（Host & Device 混合编译，生成一个 .o 文件）
- 支持 `__gm__` 全局变量（对标 CUDA `__device__`）
- 支持芯片：310P、A2、A3、A5

**不支持**：
- AICPU 算子全局变量
- GE 入图
- static 修饰的全局变量

---

## Design

### 新增接口

| 接口 | 功能 |
|------|------|
| aclrtGetSymbolAddress | 获取符号设备地址 |
| aclrtGetSymbolSize | 获取符号大小 |
| aclrtMemcpyFromSymbol | 从符号拷贝数据（同步） |
| aclrtMemcpyFromSymbolAsync | 从符号拷贝数据（异步） |
| aclrtMemcpyToSymbol | 拷贝数据到符号（同步） |
| aclrtMemcpyToSymbolAsync | 拷贝数据到符号（异步） |
| rtRegisterVariable | 注册符号映射（pkg_inc） |

**异步接口**：需传入有效 stream，返回后需流同步才能访问数据。

### 数据结构

```cpp
struct SymbolEntry {
    void *binHandle;              // Program 指针
    const void *hostVar;          // host 符号指针（查找键）
    const char *deviceVarName;    // 设备符号名
    uint32_t deviceSymbolOffset;  // 符号偏移量
    uint32_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 属性标志
};
```

### 地址计算

```
devAddr = baseAddrAlign_[deviceId] + offset
```

### 关键流程

1. **注册**：编译器调用 rtRegisterVariable，建立 hostVar → offset 映射
2. **查询**：Lookup(hostVar) → GetBinAlignBaseAddr(deviceId) → 计算 devAddr
3. **拷贝**：查询地址 + rtMemcpy（同步）或 rtMemcpyAsync（异步）
4. **清理**：Program::~Program() 调用 RemoveByBinHandle
