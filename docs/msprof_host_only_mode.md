# msprof Host-Only Mode 实现计划

## 1. 问题背景

### 1.1 现状问题

msprof（CANN Runtime Profiling 组件）目前强依赖于 NPU 驱动包（libascend_hal.so）。在通用服务器场景下，用户希望使用 msprof 收集主机侧性能数据，但不需要 NPU 相关功能。当前实现存在以下问题：

- **启动失败**：当系统未安装 NPU 驱动包时，`AscendHalAdaptor::Init()` 中的 `dlopen` 加载失败导致 msprof 直接退出
- **功能缺失**：即使只需要收集主机侧数据（CPU、内存、进程等），也无法启动 msprof
- **限制使用场景**：无法在无 NPU 硬件的通用服务器上部署和使用

### 1.2 技术背景

#### 当前架构

```
┌─────────────────────────────────────────┐
│           msprof Application            │
├─────────────────────────────────────────┤
│         ConfigManager                   │
│    (配置管理、功能开关控制)              │
├─────────────────────────────────────────┤
│     Platform (平台抽象层)               │
│  ┌──────────────────────────────────┐  │
│  │    AscendHalAdaptor (HAL适配器)  │  │
│  │  - dlopen 加载 libascend_hal.so  │  │
│  │  - dlsym 加载驱动函数指针         │  │
│  │  - 封装 45+ 个驱动 API             │  │
│  └──────────────────────────────────┘  │
├─────────────────────────────────────────┤
│     Data Collection                     │
│  ┌─────────────┬─────────────────────┐  │
│  │ Host Side   │   NPU Side         │  │
│  │ (CPU/Mem/   │   (AI Core/AI CPU) │  │
│  │  Process)   │   Stream/Event)    │  │
│  └─────────────┴─────────────────────┘  │
└─────────────────────────────────────────┘
```

#### 关键问题点

1. **dlopen 失败处理** (`src/dfx/msprof/collector/dvvp/common/platform/platform.cpp:~436`)
   ```cpp
   void *handle = dlopen(drvLibPath.c_str(), RTLD_LAZY);
   if (handle == nullptr) {
       dvpError_ << "Failed to load " << drvLibPath << ": " << dlerror();
       // 当前：返回 PROFILING_FAILED，导致 msprof 退出
       return PROFILING_FAILED;
   }
   ```

2. **ConfigManager 的 NOT_SUPPORT 处理**
   - 已有逻辑：当获取芯片 ID 失败时，设置 `HELPER_DEVICE_TYPE`
   - 可以复用此机制来禁用 NPU 功能

3. **驱动 API 返回值**
   - `DRV_ERROR_NOT_SUPPORT` (0x70005)：表示功能不支持
   - ConfigManager 已处理此返回码

### 1.3 需求目标

支持 msprof 在无 NPU 驱动包环境下运行，提供以下能力：

- ✅ msprof 能够成功启动（不因 dlopen 失败而退出）
- ✅ 主机侧性能数据收集功能正常工作
- ✅ NPU 侧功能自动禁用（返回 NOT_SUPPORT）
- ✅ 保持向后兼容（有驱动时功能完整）
- ✅ 自动检测（无需用户配置）

## 2. 解决方案设计

### 2.1 整体设计思路

**核心策略**：将 dlopen 失败从"致命错误"改为"非致命条件"

```
┌─────────────────────────────────────────────────────────────┐
│                    msprof 启动流程                          │
└─────────────────────────────────────────────────────────────┘
                             │
                             ▼
                 ┌───────────────────────┐
                 │  AscendHalAdaptor::   │
                 │       Init()          │
                 └───────────────────────┘
                             │
             ┌───────────────┴───────────────┐
             │                               │
             ▼                               ▼
    ┌────────────────┐              ┌────────────────┐
    │  dlopen 成功   │              │  dlopen 失败   │
    └────────────────┘              └────────────────┘
             │                               │
             ▼                               ▼
    ┌────────────────┐              ┌────────────────┐
    │driverAvailable │              │driverAvailable │
    │    = true      │              │   = false      │
    └────────────────┘              └────────────────┘
             │                               │
             └───────────────┬───────────────┘
                             ▼
                 ┌───────────────────────┐
                 │  返回 PROFILING_       │
                 │       SUCCESS          │
                 └───────────────────────┘
                             │
                             ▼
                 ┌───────────────────────┐
                 │  ConfigManager 初始化  │
                 └───────────────────────┘
                             │
             ┌───────────────┴───────────────┐
             │                               │
             ▼                               ▼
    ┌────────────────┐              ┌────────────────┐
    │ driver = true  │              │driver = false  │
    │调用驱动 API    │              │HAL 返回         │
    │完整功能        │              │NOT_SUPPORT     │
    └────────────────┘              └────────────────┘
```

### 2.2 设计原则

1. **最小侵入**：只修改核心功能代码，不改动格式、版权等无关内容
2. **向后兼容**：有驱动环境功能完全不受影响
3. **自动检测**：无需用户配置或命令行参数
4. **优雅降级**：NPU 功能不可用时，主机功能正常
5. **代码复用**：利用现有的 NOT_SUPPORT 处理机制

### 2.3 技术方案

#### 方案 A：可用性标志（采用）

在 `AscendHalAdaptor` 类中添加 `driverAvailable_` 标志：

```cpp
class AscendHalAdaptor {
private:
    bool driverAvailable_{false};  // 驱动是否可用

public:
    bool IsDriverAvailable() const;
};
```

**修改点**：

1. **Init() 方法** - dlopen 失败时不退出
   ```cpp
   void *handle = dlopen(drvLibPath.c_str(), RTLD_LAZY);
   if (handle == nullptr) {
       dvpInfo_ << "Driver library not available, running in host-only mode";
       driverAvailable_ = false;
       return PROFILING_SUCCESS;  // 修改前：PROFILING_FAILED
   }
   driverAvailable_ = true;
   ```

2. **HAL 包装方法** - 返回 NOT_SUPPORT
   ```cpp
   int32_t AscendHalAdaptor::HalGetAPIVersion(uint32_t *apiVersion) {
       if (!driverAvailable_) {
           return DRV_ERROR_NOT_SUPPORT;
       }
       // 原有逻辑...
   }
   ```

3. **Platform 层** - 增强检查
   ```cpp
   int32_t Platform::DrvGetApiVersion(uint32_t *apiVersion) {
       if (!ascendHalAdaptor_.IsDriverAvailable()) {
           dvpInfo_ << "Driver not available, skipping API version check";
           return DRV_ERROR_NOT_SUPPORT;
       }
       // 原有逻辑...
   }
   ```

**优点**：
- ✅ 改动最小（2 个文件，约 40 行）
- ✅ 清晰易懂，易于维护
- ✅ 不影响其他代码路径
- ✅ 性能开销极小（一次标志检查）

**缺点**：
- 需要修改多个 HAL 包装方法（目前修改 3 个关键方法）

#### 方案 B：全局状态管理（不采用）

使用全局变量或单例管理驱动状态。

**优点**：代码集中管理

**缺点**：
- ❌ 全局状态增加复杂度
- ❌ 可能影响并发场景
- ❌ 违反最小改动原则

#### 方案 C：异常机制（不采用）

使用异常处理 dlopen 失败。

**缺点**：
- ❌ C 代码不适用
- ❌ 异常处理开销大
- ❌ 项目未使用异常机制

### 2.4 影响范围分析

#### 直接修改的文件

| 文件 | 修改内容 | 代码量 |
|-----|---------|-------|
| `platform.h` | 添加 `driverAvailable_` 成员变量、`IsDriverAvailable()` 方法 | ~5 行 |
| `platform.cpp` | 修改 `Init()`、添加 `IsDriverAvailable()` 实现、修改 3 个 HAL 方法 | ~35 行 |

#### 间接影响的组件

1. **ConfigManager**
   - 已有 NOT_SUPPORT 处理逻辑
   - 自动禁用 NPU 功能
   - 无需修改

2. **数据收集层**
   - 主机侧收集器：无影响
   - NPU 侧收集器：收到 NOT_SUPPORT 后跳过

3. **上层应用**
   - msprof 主程序：无影响
   - 用户命令：无变化

#### 不影响的部分

- ✅ 驱动库加载逻辑（LoadDlsymApi）
- ✅ 42 个其他 HAL 包装方法
- ✅ Stub 库生成（h2c.py）
- ✅ 所有测试文件
- ✅ 文档和注释
- ✅ 格式和版权

## 3. 实现细节

### 3.1 核心代码修改

#### 3.1.1 platform.h

```cpp
// 文件: src/dfx/msprof/collector/dvvp/common/platform/platform.h

class AscendHalAdaptor {
public:
    // ... 现有方法 ...

    bool IsDriverAvailable() const;

private:
    void *handle_{nullptr};
    int32_t dvpError_{0};
    bool driverAvailable_{false};  // 新增：驱动可用性标志
};
```

#### 3.1.2 platform.cpp

##### (1) Init() 方法

```cpp
// 文件: src/dfx/msprof/collector/dvvp/common/platform/platform.cpp
// 行号: ~436

rtError_t AscendHalAdaptor::Init()
{
    std::lock_guard<std::mutex> lock(loadDlsymLock_);
    if (handle_ != nullptr) {
        return PROFILING_SUCCESS;
    }

    std::string drvLibPath = GetDrvLibPath();
    dvpDebug_ << "Loading driver library: " << drvLibPath;

    void *handle = dlopen(drvLibPath.c_str(), RTLD_LAZY);
    if (handle == nullptr) {
        dvpInfo_ << "Driver library not available, running in host-only mode. "
                  << "Error: " << dlerror();
        driverAvailable_ = false;  // 新增：设置标志
        return PROFILING_SUCCESS;   // 修改：原为 PROFILING_FAILED
    }

    dvpInfo_ << "Driver library loaded successfully";
    driverAvailable_ = true;  // 新增：设置标志

    handle_ = handle;
    // ... 原有 dlsym 加载逻辑 ...
}
```

##### (2) IsDriverAvailable() 方法

```cpp
// 文件: src/dfx/msprof/collector/dvvp/common/platform/platform.cpp
// 新增方法

bool AscendHalAdaptor::IsDriverAvailable() const
{
    return driverAvailable_;
}
```

##### (3) HalGetAPIVersion() 方法

```cpp
// 文件: src/dfx/msprof/collector/dvvp/common/platform/platform.cpp

int32_t AscendHalAdaptor::HalGetAPIVersion(uint32_t *apiVersion)
{
    if (!driverAvailable_) {  // 新增：检查驱动可用性
        return DRV_ERROR_NOT_SUPPORT;
    }

    if (funcGetAPIVersion_ == nullptr) {
        dvpError_ << "funcGetAPIVersion_ is nullptr";
        return DRV_ERROR_NOT_SUPPORT;
    }

    return funcGetAPIVersion_(apiVersion);
}
```

##### (4) DrvGetDeviceSplitMode() 方法

```cpp
// 文件: src/dfx/msprof/collector/dvvp/common/platform/platform.cpp

int32_t AscendHalAdaptor::DrvGetDeviceSplitMode(int32_t devicePhyId, int32_t *mode)
{
    if (!driverAvailable_) {  // 新增：检查驱动可用性
        return DRV_ERROR_NOT_SUPPORT;
    }

    if (funcGetDeviceSplitMode_ == nullptr) {
        dvpError_ << "funcGetDeviceSplitMode_ is nullptr";
        return DRV_ERROR_NOT_SUPPORT;
    }

    return funcGetDeviceSplitMode_(devicePhyId, mode);
}
```

##### (5) Platform::DrvGetApiVersion() 方法

```cpp
// 文件: src/dfx/msprof/collector/dvvp/common/platform/platform.cpp

int32_t Platform::DrvGetApiVersion(uint32_t *apiVersion)
{
    // 新增：检查驱动是否可用
    if (!ascendHalAdaptor_.IsDriverAvailable()) {
        dvpInfo_ << "Driver not available, skipping API version check";
        return DRV_ERROR_NOT_SUPPORT;
    }

    int32_t ret = ascendHalAdaptor_.HalGetAPIVersion(apiVersion);
    if (ret != DRV_ERROR_NONE) {
        // 区分：驱动不可用 vs 调用失败
        if (ret == DRV_ERROR_NOT_SUPPORT) {
            dvpDebug_ << "Driver API not supported";
        } else {
            dvpError_ << "Failed to get driver API version, ret: " << ret;
        }
        return ret;
    }

    dvpInfo_ << "Driver API version: " << *apiVersion;
    return DRV_ERROR_NONE;
}
```

### 3.2 数据流分析

#### 场景 1：有驱动环境

```
1. msprof 启动
   ↓
2. AscendHalAdaptor::Init()
   ├─ dlopen("libascend_hal.so") → 成功
   └─ driverAvailable_ = true
   ↓
3. ConfigManager::Init()
   ├─ DrvGetApiVersion() → 返回版本号
   ├─ 获取芯片 ID → 成功
   └─ 启用 NPU 功能
   ↓
4. 数据收集
   ├─ Host 收集器 ✓
   └─ NPU 收集器 ✓
```

#### 场景 2：无驱动环境

```
1. msprof 启动
   ↓
2. AscendHalAdaptor::Init()
   ├─ dlopen("libascend_hal.so") → 失败
   ├─ 日志：running in host-only mode
   ├─ driverAvailable_ = false
   └─ 返回 SUCCESS（不退出）
   ↓
3. ConfigManager::Init()
   ├─ DrvGetApiVersion() → 返回 NOT_SUPPORT
   ├─ 获取芯片 ID → 失败（NOT_SUPPORT）
   ├─ 设置 HELPER_DEVICE_TYPE
   └─ 禁用 NPU 功能
   ↓
4. 数据收集
   ├─ Host 收集器 ✓
   └─ NPU 收集器 ✗（跳过）
```

### 3.3 错误码处理

| 错误码 | 含义 | 处理方式 |
|-------|------|---------|
| `DRV_ERROR_NONE` (0x0) | 成功 | 正常处理 |
| `DRV_ERROR_NOT_SUPPORT` (0x70005) | 功能不支持 | ConfigManager 禁用 NPU 功能 |
| `DRV_ERROR_INVALID_PARAM` (0x70001) | 无效参数 | 错误处理 |
| `DRV_ERROR_NOT_FOUND` (0x70004) | 未找到 | 错误处理 |

### 3.4 日志输出

| 场景 | 日志级别 | 日志内容 |
|-----|---------|---------|
| 驱动加载成功 | INFO | "Driver library loaded successfully" |
| 驱动加载失败 | INFO | "Driver library not available, running in host-only mode" |
| HAL 调用（驱动可用） | INFO | "Driver API version: X" |
| HAL 调用（驱动不可用） | INFO | "Driver not available, skipping API version check" |

## 4. 测试计划

### 4.1 测试环境

#### 环境配置

| 环境 | NPU 硬件 | 驱动包 | 运行时包 |
|-----|---------|-------|---------|
| **环境 A** | ✓ | ✓ | ✓ |
| **环境 B** | ✗ | ✗ | ✓ |

#### 测试命令

```bash
# 编译
bash build.sh --cov -j4

# 部署到环境 A（有驱动）
scp output/cann-npu-runtime_9.0.0_linux-aarch64.run server-a:~/
ssh server-a
./cann-npu-runtime_9.0.0_linux-aarch64.run --install --quiet

# 部署到环境 B（无驱动）
scp output/cann-npu-runtime_9.0.0_linux-aarch64.run server-b:~/
ssh server-b
./cann-npu-runtime_9.0.0_linux-aarch64.run --install --quiet
```

### 4.2 功能测试

#### 4.2.1 无驱动环境测试（环境 B）

**测试用例 1：基础启动测试**

```bash
# 目标：验证 msprof 能够成功启动
msprof --help
```

**预期结果**：
- ✅ 显示帮助信息（不退出）
- ✅ 日志中包含 "running in host-only mode"

---

**测试用例 2：主机系统监控**

```bash
# 目标：验证主机 CPU 使用率收集
msprof --host-cpu-usage --interval 1 --duration 5 --output ./result_cpu

# 检查输出
ls -la ./result_cpu/
cat ./result_cpu/msprof_data_*.json | jq .
```

**预期结果**：
- ✅ 命令执行成功（退出码 0）
- ✅ 生成数据文件
- ✅ JSON 中包含 CPU 使用率数据
- ✅ 无 NPU 相关数据

---

**测试用例 3：主机内存监控**

```bash
# 目标：验证主机内存使用情况收集
msprof --host-mem-usage --interval 1 --duration 5 --output ./result_mem

# 检查输出
cat ./result_mem/msprof_data_*.json | jq .
```

**预期结果**：
- ✅ 命令执行成功
- ✅ 生成内存使用数据
- ✅ 无 NPU 相关错误

---

**测试用例 4：进程监控**

```bash
# 目标：验证指定进程的性能数据收集
# 启动一个测试进程
stress-ng --cpu 1 --timeout 60 &
PID=$!

# 收集数据
msprof --host-process-usage --pid $PID --interval 1 --duration 5 --output ./result_proc

# 检查输出
cat ./result_proc/msprof_data_*.json | jq .
```

**预期结果**：
- ✅ 收集到指定进程的 CPU、内存数据
- ✅ 数据格式正确

---

**测试用例 5：NPU 功能禁用验证**

```bash
# 目标：验证 NPU 功能被正确禁用
msprof --sys-devices 0 --applications ./test_app --output ./result_npu
```

**预期结果**：
- ✅ 命令执行（不报错退出）
- ✅ 日志中显示 NPU 功能不可用
- ✅ 仅收集主机侧数据

#### 4.2.2 有驱动环境测试（环境 A）

**测试用例 6：完整功能回归测试**

```bash
# 目标：验证 NPU 功能正常工作
msprof --sys-devices 0 --applications ./test_app --output ./result_full

# 检查输出
cat ./result_full/msprof_data_*.json | jq .
```

**预期结果**：
- ✅ NPU 数据正常收集
- ✅ Host 数据正常收集
- ✅ 无任何功能异常

---

**测试用例 7：版本兼容性测试**

```bash
# 目标：验证 API 版本获取
msprof --api-version

# 预期输出：
# Driver API Version: X.X.X
```

**预期结果**：
- ✅ 显示驱动 API 版本
- ✅ 无错误日志

#### 4.2.3 压力测试

**测试用例 8：长时间运行测试**

```bash
# 目标：验证长期稳定性
msprof --host-sys-usage --interval 1 --duration 3600 --output ./result_stress
```

**预期结果**：
- ✅ 持续运行 1 小时无崩溃
- ✅ 内存使用稳定
- ✅ 数据收集正常

---

**测试用例 9：并发启动测试**

```bash
# 目标：验证多实例并发
for i in {1..5}; do
    msprof --host-cpu-usage --interval 1 --duration 10 --output ./result_$i &
done
wait
```

**预期结果**：
- ✅ 5 个实例都成功运行
- ✅ 无资源冲突
- ✅ 数据完整

### 4.3 集成测试

**测试用例 10：完整工作流测试**

```bash
# 场景：用户在无 NPU 环境下进行应用性能分析

# 1. 启动应用
./my_application &
APP_PID=$!

# 2. 启动主机监控
msprof --host-process-usage --pid $APP_PID --interval 1 --duration 60 --output ./perf_data &

# 3. 运行应用负载
# ... 应用执行 ...

# 4. 等待监控完成
wait

# 5. 分析结果
cat ./perf_data/msprof_data_*.json | jq '.[] | select(.type=="cpu_usage")'
```

**预期结果**：
- ✅ 完整工作流顺畅
- ✅ 数据可分析
- ✅ 满足用户需求

### 4.4 回归测试清单

| 测试项 | 测试命令 | 预期结果 | 状态 |
|-------|---------|---------|------|
| 启动测试 | `msprof --help` | 成功显示 | ⬜ |
| CPU 监控 | `msprof --host-cpu-usage` | 收集数据 | ⬜ |
| 内存监控 | `msprof --host-mem-usage` | 收集数据 | ⬜ |
| 进程监控 | `msprof --host-process-usage` | 收集数据 | ⬜ |
| NPU 禁用 | `msprof --sys-devices 0` | 仅主机数据 | ⬜ |
| 完整功能 | `msprof --sys-devices 0` | 全功能正常 | ⬜ |
| 长期运行 | 1 小时连续 | 无崩溃 | ⬜ |
| 并发测试 | 5 实例并发 | 无冲突 | ⬜ |

### 4.5 性能测试

**测试指标**：

| 指标 | 测试方法 | 目标值 |
|-----|---------|-------|
| 启动时间 | `time msprof --help` | < 100ms |
| CPU 开销 | `top` 监控 msprof 进程 | < 5% |
| 内存开销 | `pmap` 检查 | < 100MB |
| 数据收集延迟 | 测试间隔 vs 实际间隔 | 误差 < 10% |

### 4.6 自动化测试脚本

```bash
#!/bin/bash
# 文件: tests/msprof_host_only_mode_test.sh

set -e

TEST_DIR="./test_results"
mkdir -p $TEST_DIR

echo "=== msprof Host-Only Mode Test Suite ==="
echo ""

# Test 1: Startup
echo "Test 1: Startup Test"
if msprof --help > $TEST_DIR/startup.log 2>&1; then
    echo "  ✓ Startup successful"
else
    echo "  ✗ Startup failed"
    cat $TEST_DIR/startup.log
    exit 1
fi

# Test 2: Host CPU monitoring
echo "Test 2: Host CPU Monitoring"
if msprof --host-cpu-usage --interval 1 --duration 5 --output $TEST_DIR/cpu > $TEST_DIR/cpu.log 2>&1; then
    echo "  ✓ CPU monitoring successful"
else
    echo "  ✗ CPU monitoring failed"
    cat $TEST_DIR/cpu.log
    exit 1
fi

# Test 3: Host memory monitoring
echo "Test 3: Host Memory Monitoring"
if msprof --host-mem-usage --interval 1 --duration 5 --output $TEST_DIR/mem > $TEST_DIR/mem.log 2>&1; then
    echo "  ✓ Memory monitoring successful"
else
    echo "  ✗ Memory monitoring failed"
    cat $TEST_DIR/mem.log
    exit 1
fi

# Test 4: Process monitoring
echo "Test 4: Process Monitoring"
stress-ng --cpu 1 --timeout 30 > /dev/null 2>&1 &
STRESS_PID=$!
sleep 2
if msprof --host-process-usage --pid $STRESS_PID --interval 1 --duration 5 --output $TEST_DIR/proc > $TEST_DIR/proc.log 2>&1; then
    echo "  ✓ Process monitoring successful"
else
    echo "  ✗ Process monitoring failed"
    cat $TEST_DIR/proc.log
    exit 1
fi
wait $STRESS_PID 2>/dev/null || true

# Test 5: Data validation
echo "Test 5: Data Validation"
if [ -f "$TEST_DIR/cpu/msprof_data_*.json" ]; then
    echo "  ✓ Data files generated"
else
    echo "  ✗ No data files found"
    exit 1
fi

echo ""
echo "=== All tests passed ==="
```

### 4.7 缺陷管理

| ID | 严重程度 | 描述 | 状态 |
|----|---------|------|------|
| - | - | - | - |

## 5. 风险评估与缓解

### 5.1 技术风险

| 风险 | 影响 | 概率 | 缓解措施 |
|-----|------|------|---------|
| 破坏现有 NPU 功能 | 高 | 低 | 完整回归测试、代码审查 |
| 性能开销增加 | 中 | 低 | 性能测试、基准对比 |
| 并发安全问题 | 高 | 低 | 现有锁机制、并发测试 |
| 日志信息泄露 | 低 | 低 | 敏感信息审查 |

### 5.2 兼容性风险

| 风险 | 影响 | 概率 | 缓解措施 |
|-----|------|------|---------|
| 不同驱动版本兼容性 | 中 | 中 | 多版本测试、抽象层设计 |
| 不同架构兼容性 | 中 | 低 | 跨架构测试 |
| 旧版本运行时兼容性 | 低 | 低 | 版本矩阵测试 |

### 5.3 运维风险

| 风险 | 影响 | 概率 | 缓解措施 |
|-----|------|------|---------|
| 诊断困难（功能异常） | 中 | 低 | 详细日志、错误码规范 |
| 用户困惑（NPU 功能不可用） | 低 | 中 | 文档说明、错误提示 |
| 升级回退问题 | 中 | 低 | 版本管理、回滚预案 |

## 6. 实施时间表

### 6.1 开发阶段

| 阶段 | 任务 | 预计时间 | 负责人 | 状态 |
|-----|------|---------|-------|------|
| **开发** | 代码实现 | 2 天 | 开发者 | ✅ 已完成 |
| **编译** | 构建验证 | 0.5 天 | 开发者 | ✅ 已完成 |
| **自测** | 基础测试 | 1 天 | 开发者 | ✅ 已完成 |

### 6.2 测试阶段

| 阶段 | 任务 | 预计时间 | 负责人 | 状态 |
|-----|------|---------|-------|------|
| **单元测试** | 单元测试补充 | 1 天 | 开发者 | ⏳ 待开始 |
| **功能测试** | 无驱动环境测试 | 2 天 | 测试工程师 | ⏳ 待开始 |
| **回归测试** | 有驱动环境测试 | 2 天 | 测试工程师 | ⏳ 待开始 |
| **集成测试** | 完整工作流测试 | 1 天 | 测试工程师 | ⏳ 待开始 |

### 6.3 交付阶段

| 阶段 | 任务 | 预计时间 | 负责人 | 状态 |
|-----|------|---------|-------|------|
| **代码审查** | MR Review | 1 天 | Reviewer | ⏳ 待开始 |
| **文档更新** | 用户文档更新 | 0.5 天 | 技术文档 | ⏳ 待开始 |
| **发布准备** | 版本打包 | 0.5 天 | 发布工程师 | ⏳ 待开始 |

### 6.4 里程碑

- **M1**：代码完成 ✅ (已完成)
- **M2**：编译通过 ✅ (已完成)
- **M3**：功能测试通过 ⏳ (进行中)
- **M4**：回归测试通过 ⏳ (未开始)
- **M5**：代码合并 ⏳ (未开始)
- **M6**：版本发布 ⏳ (未开始)

## 7. 验收标准

### 7.1 功能验收

- [ ] msprof 在无驱动环境下成功启动
- [ ] 主机侧性能数据收集正常工作
- [ ] NPU 侧功能在无驱动时被禁用
- [ ] 有驱动环境下 NPU 功能正常
- [ ] 无功能回归（向后兼容）

### 7.2 质量验收

- [ ] 编译无警告
- [ ] 代码审查通过
- [ ] 单元测试覆盖率 ≥ 80%
- [ ] 功能测试通过率 100%
- [ ] 无 P0/P1 级 Bug

### 7.3 性能验收

- [ ] 启动时间 < 100ms
- [ ] 运行时 CPU 开销 < 5%
- [ ] 运行时内存开销 < 100MB
- [ ] 数据收集延迟 < 10% 误差

### 7.4 文档验收

- [ ] 用户文档更新完成
- [ ] 开发文档更新完成
- [ ] 测试报告完整
- [ ] 变更说明清晰

## 8. 附录

### 8.1 相关文档

- [CANN Runtime 编程指南](./02_dev_guide/dev_guide.md)
- [msprof 使用手册](# 待链接)
- [CANN 错误码参考](# 待链接)

### 8.2 相关 Issue / MR

- **MR**: https://gitcode.com/jinyingqi/runtime_server/merge_requests (待创建)
- **分支**: `general_server`
- **Commit**: `aaa42a99`

### 8.3 关键代码位置

| 功能 | 文件 | 行号 |
|-----|------|------|
| dlopen 处理 | platform.cpp | ~436 |
| driverAvailable_ 定义 | platform.h | AscendHalAdaptor 类 |
| IsDriverAvailable() | platform.cpp | 新增方法 |
| HalGetAPIVersion() | platform.cpp | ~460 |
| DrvGetDeviceSplitMode() | platform.cpp | ~520 |
| Platform::DrvGetApiVersion() | platform.cpp | ~540 |

### 8.4 术语表

| 术语 | 说明 |
|-----|------|
| msprof | CANN Runtime 性能分析工具 |
| HAL (Hardware Abstraction Layer) | 硬件抽象层 |
| libascend_hal.so | NPU 驱动动态库 |
| dlopen | Linux 动态库加载函数 |
| dlsym | Linux 符号查找函数 |
| DRV_ERROR_NOT_SUPPORT | 驱动错误码：功能不支持 (0x70005) |
| HELPER_DEVICE_TYPE | 设备类型标识（无 NPU 时设置） |

### 8.5 变更历史

| 版本 | 日期 | 修改人 | 变更说明 |
|-----|------|-------|---------|
| v1.0 | 2026-03-21 | CANNBot | 初始版本 |
