# Step 3 代码修改输出

## A1: 文件迁移

### 原文件→新文件映射表

| 原文件 | 新文件 | 迁移函数数 |
|---|---|---|
| core/src/task/task_info/davinci_kernel_task.cc | core/src/task/task_info/davinci/davinci_kernel_task.cc | 38 (基础函数) |
| core/src/task/task_info/davinci_kernel_task.cc + feature/ffts/davinci_kernel_task.cc + core/src/task/v100/davinci_task.cc | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc | 14 (v100函数) |
| core/src/task/task_info/davinci_kernel_task.cc + core/src/task/v200_base/davinci_task.cc + core/src/task/v200_base/stars_david.cc | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc | 6 (v200_base函数) |
| core/src/task/v200/aix_task_to_sqe.cc | core/src/task/task_info/davinci/davinci_kernel_task_v200.cc | 4 (v200函数) |
| core/src/task/v201/aix_task_to_sqe.cc | core/src/task/task_info/davinci/davinci_kernel_task_v201.cc | 4 (v201函数) |

### 头文件变更

| 头文件 | 变更内容 |
|---|---|
| core/src/task/inc/davinci_kernel_task.h | 仅保留基础函数声明 |
| core/src/task/inc/task_info_v100.h | 补充 11 个 v100 专用函数声明 |
| core/inc/sqe/v200_base/stars_david.hpp | 补充 v200_base 专用函数声明（含 StarsV2 前缀） |

### 函数完整性验证

- [x] davinci_kernel_task.cc: 38 个基础函数完整
- [x] davinci_kernel_task_v100.cc: 14 个 v100 函数完整（含 HCCL 错误处理逻辑）
- [x] davinci_kernel_task_v200_base.cc: 6 个 v200_base 函数完整
- [x] davinci_kernel_task_v200.cc: 4 个 v200 函数完整
- [x] davinci_kernel_task_v201.cc: 4 个 v201 函数完整
- [x] StarsV2SetStarsResultForDavinciTask 改名正确

## A2: 旧文件清理

### 已删除文件列表

| 文件 | 删除原因 |
|---|---|
| core/src/task/task_info/davinci_kernel_task.cc | 所有函数已迁移到 davinci/ 子目录 |
| feature/ffts/davinci_kernel_task.cc | 3个函数已迁移到 davinci_kernel_task.cc 和 davinci_kernel_task_v100.cc |
| core/src/task/v200/aix_task_to_sqe.cc | 所有函数已迁移到 davinci_kernel_task_v200.cc |
| core/src/task/v201/aix_task_to_sqe.cc | 所有函数已迁移到 davinci_kernel_task_v201.cc |

### 已恢复文件（不在重构范围内）

| 文件 | 恢复原因 |
|---|---|
| core/src/task/v100/davinci_task.cc | DavinciMultipleTaskUnInit 属于 MULTIPLE_TASK 任务，不在重构范围 |
| core/src/task/v200_base/davinci_task.cc | DavinciMultipleTaskUnInit 属于 MULTIPLE_TASK 任务，不在重构范围 |

### 空目录清理

无空目录需要清理。

### 残留检查

- [x] cmake/ 目录无旧路径残留
- [x] tests/ 目录无旧路径残留

## B: 头文件迁移

### 头文件状态

| 头文件 | 状态 | 说明 |
|---|---|---|
| core/src/task/inc/davinci_kernel_task.h | 保留 | 仅包含基础函数声明 |
| core/src/task/inc/task_info_v100.h | 已更新 | 补充 11 个 v100 专用函数声明 |
| core/inc/sqe/v200_base/stars_david.hpp | 已更新 | 补充 v200_base 专用函数声明 |

### Include 更新

| UT 文件 | 更新内容 |
|---|---|
| tests/ut/runtime/runtime/test/rt_utest_set_device_failure_mode.cc | 添加 `#include "task_info_v100.h"` |
| tests/ut/runtime/runtime/test/platform/910B/rt_utest_dcache_lock.cc | 添加 `#include "task_info_v100.h"` |
| tests/ut/runtime/runtime/test/platform/910B/rt_utest_aicpu_err_msg.cc | 添加 `#include "task_info_v100.h"` |
| tests/ut/runtime/runtime/test/platform/910B/rt_utest_customer_stack_size.cc | 添加 `#include "task_info_v100.h"` |
| tests/ut/runtime/runtime/test/platform/910B/rt_utest_task_stars.cc | 添加 `#include "task_info_v100.h"` |

## C: CMake修改

### 已修改的 CMake 文件

| CMake 文件 | 修改内容 |
|---|---|
| cmake/tiny.cmake | 更新 4 处路径（含恢复 v100/davinci_task.cc） |
| cmake/runtime.cmake | 更新 4 处路径（含恢复 v100/davinci_task.cc） |
| cmake/v200.cmake | 更新 6 处路径（含恢复 v200_base/davinci_task.cc） |
| cmake/cmodel.cmake | 更新 8 处路径（含恢复 v200_base/davinci_task.cc） |
| tests/ut/runtime/runtime/CMakeLists.txt | 更新 9 处路径（含恢复 v100/v200_base/davinci_task.cc） |
| tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt | 更新 4 处路径 |

### 路径映射

| 旧路径 | 新路径 |
|---|---|
| core/src/task/task_info/davinci_kernel_task.cc | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| feature/ffts/davinci_kernel_task.cc | (删除，函数已迁移) |
| core/src/task/v200/aix_task_to_sqe.cc | core/src/task/task_info/davinci/davinci_kernel_task_v200.cc |
| core/src/task/v201/aix_task_to_sqe.cc | core/src/task/task_info/davinci/davinci_kernel_task_v201.cc |

### 残留验证

- [x] cmake/ 目录无旧路径残留
- [x] tests/ 目录无旧路径残留

## 汇总验证

### 迁移-删除配对验证

- [x] 每个迁移的新文件都有对应的旧文件删除记录
- [x] 无孤立新增/删除

### David注册检查

- [x] stars_david.cc 无 g_toDavidSqeFunc 赋值修改
- [x] 注册语句已更新为 StarsV2 前缀名（符合 M1 规则）

### 编译验证

- [x] build.sh 编译成功
- [x] runtime_ut_common: 541 tests passed
- [x] runtime_ut_910b: 全部通过
