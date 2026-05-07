# Pull Request

## 描述
将 14 个任务类型的操作函数按硬件版本(v100/v200/v201)分离，消除版本间耦合：

**重构范围**：
- CREATE_L2_ADDR, FUSION_ISSUE, ALLOC_DSA_ADDR, PCTRACE_ENABLE, GET_DEVICE_MSG
- HOSTFUNC_CALLBACK, NPU_GET_FLOAT_STATUS, NPU_CLEAR_FLOAT_STATUS, WRITE_VALUE
- GET_STARS_VERSION, FLIP, TASK_SQE_UPDATE, UPDATE_ADDRESS, COMMON_CMD

**重构目标**：
- 按芯片版本(v100/v200_base/v200/v201)分离函数到独立文件
- 统一目录结构(task_info/{task}/)和文件命名规范
- 迁移头文件声明到对应版本头文件
- 更新6个CMake文件适配新文件结构

## 关联的Issue
- **父需求（需求来源）**：[Issue #331](https://gitcode.com/cann/runtime/issues/331)
- **子需求（需求方案）**：[Issue #482](https://gitcode.com/cann/runtime/issues/482)

Related #331, #482

## 变更类型
请选择本次引入的变更类型（勾选对应项）：
- [ ] 🐛 Bug 修复
- [ ] ✨ 新功能
- [ ] 💄 代码风格更新（格式化，局部变量）
- [x] ♻️ 重构（既不修复错误也不增加功能的代码变动）
- [ ] 📦 构建过程或辅助工具的变动
- [ ] 📝 文档内容更新

## 如何测试
1. 编译验证：`bash build.sh`
2. UT验证：依次执行以下4个子测试套，确认全部 PASSED：
   - `bash tests/build_ut.sh --ut=runtime --target=runtime_ut_common -c`
   - `bash tests/build_ut.sh --ut=runtime --target=runtime_ut_910b -c`
   - `bash tests/build_ut.sh --ut=runtime --target=runtime_ut_david -c`
   - `bash tests/build_ut.sh --ut=runtime --target=runtime_ut_v201 -c`

## 核对清单
- [x] 我的代码遵循了项目的代码风格
- [x] 我已对代码进行了自测
- [x] 我已更新了相关的文档
- [x] 我在标题中使用了合适的类型标签（如：feat:, fix:, refactor:）
- [x] 我已经详细阅读了贡献指南（CONTRIBUTING.md）

## 其他信息

### 概要修改信息
- **任务类型**：14个（CREATE_L2_ADDR, FUSION_ISSUE, ALLOC_DSA_ADDR, PCTRACE_ENABLE, GET_DEVICE_MSG, HOSTFUNC_CALLBACK, NPU_GET_FLOAT_STATUS, NPU_CLEAR_FLOAT_STATUS, WRITE_VALUE, GET_STARS_VERSION, FLIP, TASK_SQE_UPDATE, UPDATE_ADDRESS, COMMON_CMD）
- **重构函数数**：37个（基础 20个 / v100 16个 / v200_base 1个）
- **文件变更**：新增 5个 / 修改 52个 / 删除 0个
  - **新增文件**：
    - task_info/model/kernel_fusion_task.cc（FUSION_ISSUE基础函数）
    - task_info/maintenance/float_status_task.cc（NPU_GET/CLEAR_FLOAT_STATUS基础函数）
    - task_info/maintenance/float_status_task_v100.cc（v100专用函数）
    - task_info/maintenance/float_status_task_v200_base.cc（v200_base专用函数）
    - core/src/task/inc/kernel_fusion_task.h（FUSION_ISSUE头文件）
  - **修改文件**：
    - 旧任务文件（task_info.cc移除37个已迁移函数）
    - 头文件（task_info.hpp移除16个声明，迁移到对应版本头文件）
    - 源文件（追加迁移函数到memory/maintenance/stream/profiling/stars_common目录）
    - 调用方文件（更新include路径，显式引用新头文件）
    - CMake文件（6个文件路径更新，添加mechanism dependance区块）
- **CMake变更**：6个CMake文件路径更新
  - tests/ut/runtime/runtime/CMakeLists.txt（UT主CMake）
  - tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt（910B平台UT）
  - cmake/runtime.cmake（runtime主CMake）
  - cmake/v200.cmake（v200版本CMake）
  - cmake/cmodel.cmake（CModel版本CMake）
  - cmake/tiny.cmake（tiny版本CMake）
- **代码行数变更**：21881行新增 / 21648行删除
- **完整重构表**：见 Issue #482（含37个函数详细重构路径）

### UT验证结果
- **runtime_ut_common**：✅ PASSED（1500+测试）
- **runtime_ut_910b**：✅ PASSED（351测试）
- **runtime_ut_david**：✅ PASSED（351测试）
- **runtime_ut_v201**：✅ PASSED（625+测试）

### 编译验证
- **编译产物**：build_out/cann-npu-runtime_9.0.0_linux-x86_64.run（26MB）
- **编译状态**：✅ 成功