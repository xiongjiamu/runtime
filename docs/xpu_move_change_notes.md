# XPU Move Change Notes

本次针对 XPU 目录迁移的处理，目标是“只移动，不改逻辑”。

## 纯移动内容

- `src/runtime/core/src/stream/stream_xpu_c.cc`
  -> `src/runtime/feature/xpu/stream_xpu_c.cc`
- `src/runtime/core/src/launch/xpu_aicpu_c.cc`
  -> `src/runtime/feature/xpu/xpu_aicpu_c.cc`
- 新增头文件位置：
  - `src/runtime/feature/xpu/stream_xpu_c.hpp`
  - `src/runtime/feature/xpu/xpu_aicpu_c.hpp`

### 新增扩大移动范围

- `src/runtime/core/inc/context/xpu_context.hpp`
  -> `src/runtime/feature/xpu/xpu_context.hpp`
- `src/runtime/core/src/context/xpu_context.cc`
  -> `src/runtime/feature/xpu/xpu_context.cc`
- `src/runtime/core/src/device/xpu_device.hpp`
  -> `src/runtime/feature/xpu/xpu_device.hpp`
- `src/runtime/core/src/device/xpu_device.cc`
  -> `src/runtime/feature/xpu/xpu_device.cc`
- `src/runtime/core/src/drv/xpu_driver.hpp`
  -> `src/runtime/feature/xpu/xpu_driver.hpp`
- `src/runtime/core/src/drv/xpu_driver.cc`
  -> `src/runtime/feature/xpu/xpu_driver.cc`
- `src/runtime/core/src/kernel/arg_loader/arg_loader_xpu.hpp`
  -> `src/runtime/feature/xpu/arg_loader_xpu.hpp`
- `src/runtime/core/src/kernel/arg_loader/arg_loader_xpu.cc`
  -> `src/runtime/feature/xpu/arg_loader_xpu.cc`
- `src/runtime/core/src/kernel/arg_loader/arg_manage_xpu.hpp`
  -> `src/runtime/feature/xpu/arg_manage_xpu.hpp`
- `src/runtime/core/src/kernel/arg_loader/arg_manage_xpu.cc`
  -> `src/runtime/feature/xpu/arg_manage_xpu.cc`
- `src/runtime/core/src/stream/stream_xpu.hpp`
  -> `src/runtime/feature/xpu/stream_xpu.hpp`
- `src/runtime/core/src/stream/stream_xpu.cc`
  -> `src/runtime/feature/xpu/stream_xpu.cc`
- `src/runtime/core/src/stream/stream_sqcq_manage_xpu.hpp`
  -> `src/runtime/feature/xpu/stream_sqcq_manage_xpu.hpp`
- `src/runtime/core/src/stream/stream_sqcq_manage_xpu.cc`
  -> `src/runtime/feature/xpu/stream_sqcq_manage_xpu.cc`
- `src/runtime/core/inc/task/task_manager_xpu.hpp`
  -> `src/runtime/feature/xpu/task_manager_xpu.hpp`
- `src/runtime/core/src/task/task_info/task_manager_xpu.cc`
  -> `src/runtime/feature/xpu/task_manager_xpu.cc`
- `src/runtime/core/inc/task/task_xpu.hpp`
  -> `src/runtime/feature/xpu/task_xpu.hpp`
- `src/runtime/core/src/task/task_submit/xpu/task_xpu.cc`
  -> `src/runtime/feature/xpu/task_xpu.cc`
- `src/runtime/core/inc/task/task_xpu_recycle.hpp`
  -> `src/runtime/feature/xpu/task_xpu_recycle.hpp`
- `src/runtime/core/src/task/task_recycle/xpu/task_xpu_recycle.cc`
  -> `src/runtime/feature/xpu/task_xpu_recycle.cc`
- `src/runtime/core/src/task/inc/xpu_kernel_task.h`
  -> `src/runtime/feature/xpu/xpu_kernel_task.h`
- `src/runtime/core/src/task/task_info/xpu_kernel_task.cc`
  -> `src/runtime/feature/xpu/xpu_kernel_task.cc`
- `src/runtime/core/src/common/xpu_task_fail_callback_data_manager.h`
  -> `src/runtime/feature/xpu/xpu_task_fail_callback_data_manager.h`
- `src/runtime/core/src/common/xpu_task_fail_callback_data_manager.cc`
  -> `src/runtime/feature/xpu/xpu_task_fail_callback_data_manager.cc`

## 非纯移动但必要的变动点

### 1. 旧头文件兼容入口已删除

文件：

- `src/runtime/core/inc/context/xpu_context.hpp`
- `src/runtime/core/inc/task/task_manager_xpu.hpp`
- `src/runtime/core/inc/task/task_xpu.hpp`
- `src/runtime/core/inc/task/task_xpu_recycle.hpp`
- `src/runtime/core/inc_c/stream_xpu_c.hpp`
- `src/runtime/core/inc_c/xpu_aicpu_c.hpp`
- `src/runtime/core/src/device/xpu_device.hpp`
- `src/runtime/core/src/drv/xpu_driver.hpp`
- `src/runtime/core/src/kernel/arg_loader/arg_loader_xpu.hpp`
- `src/runtime/core/src/kernel/arg_loader/arg_manage_xpu.hpp`
- `src/runtime/core/src/stream/stream_sqcq_manage_xpu.hpp`
- `src/runtime/core/src/stream/stream_xpu.hpp`
- `src/runtime/core/src/task/inc/xpu_kernel_task.h`

变动：

- 在“统一引用到 `xpu/...`”完成后，这些旧入口头文件已经删除。

原因：

- 代码和 UT 已全部改为直接引用 `xpu/...`，兼容入口不再需要保留。

### 2. 新 `.cc` 文件的 include 路径有变化

文件：

- `src/runtime/feature/xpu/xpu_task_fail_callback_data_manager.cc`
- `src/runtime/feature/xpu/stream_xpu_c.cc`
- `src/runtime/feature/xpu/xpu_aicpu_c.cc`

变动：

- 仅把头文件 include 改成新目录可用的形式，例如 `#include "xpu/stream_xpu_c.hpp"`。

说明：

- 函数实现逻辑保持与原文件一致。
- 除 include 路径外，不引入新的业务逻辑修改。

### 3. XPU 构建接线改到新路径

文件：

- `src/runtime/core/v200.cmake`
- `tests/ut/runtime/runtime/CMakeLists.txt`

变动：

- 把原来指向旧 `core/...` 路径的 XPU source list，改为指向 `feature/xpu/...` 新路径。
- UT 的 XPU source list 同步改为新路径。

原因：

- 编译系统需要从新位置编译这些 XPU 文件。

## 编译验证

- 主工程：`bash build.sh --pkg -j2`
- UT 编译：`cmake --build /root/runtime/build --target runtime_ut -j2`

说明：

- `build.sh` 在默认高并发下出现过非 XPU 模块编译进程被系统杀掉的问题，降到 `-j2` 后通过。
- 本次只做编译验证，没有执行 UT 用例。
