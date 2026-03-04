# Cond/Label 特性开发 LLT 问题总结

## 背景
- 目标命令：
  - `export ASAN_OPTIONS=handle_segv=0:detect_leaks=0`
  - `bash tests/build_ut.sh --ut runtime --target runtime_ut -- --gtest_filter='-CloudV2NpuDriverTest.*'`
- 基线已知存在偶现失败，因此需要区分“确定性问题”和“偶现问题”。

---

## 问题 1：`CloudV2ApiImplTest.ModelExecuteAsync_decorator_test` 崩溃

### 问题描述
- 用例执行时崩溃，报错 `munmap_chunk(): invalid pointer` / `SIGSEGV`。
- 调用栈落在 `TschStream` 析构路径（`RawDevice::~RawDevice -> DeleteStream -> Stream::Destructor`）。

### 原因分析
- 910B UT 的 CMake 未提交改动把目标源集切成了“混合 v100 + v200/david”组合。
- 在该组合下，`tsFftsDsaStream_` 被 Stars 回收线程路径拿到 shared_ptr 管理（`GetStreamSharedPtrById -> GetSharedPtr`），销毁阶段走到不匹配的生命周期路径，触发非法释放。

### 解决方案
- 不回退特性代码，改 CMake 组源方式：
  - 去掉 910B 目标中不该混入的整套 v200/david 源集。
  - 仅最小补齐 Cond/Label 重构所需符号（见问题 2 的方案）。
- 修复后该用例可稳定通过。

---

## 问题 2：`runtime_ut` 全量构建阶段大量 `undefined reference`

### 问题描述
- 执行全量命令时，多个目标链接失败，典型符号缺失：
  - `CondStreamActive`
  - `CondStreamSwitchExForStars`
  - `CondStreamSwitchNForStars`
  - `LabelCreateForStars` / `LabelDestroyForStars` / `LabelListCpyForStars` 等

### 原因分析
- Cond/Label 接口归一后，`api_impl.cc`、`stream.cc` 已调用新入口。
- 但 `tests/ut/runtime/runtime/CMakeLists.txt` 的 `runtimeut_src_list` / `stub_src_list` 没有完整补齐对应实现/兜底符号，导致全量目标链接缺符号。

### 解决方案
- 在 `tests/ut/runtime/runtime/CMakeLists.txt` 做最小补齐：
  - `runtimeut_src_list` 增加：
    - `src/runtime/feature/src/launch/cond_stars.cc`
    - `src/runtime/feature/src/launch/label_stars.cc`
  - `stub_src_list` 增加：
    - `tests/ut/runtime/runtime/stub/cond_launch_stub.cc`
- 结果：`make -C build runtime_ut` 可成功完成。

---

## 问题 3：补 stub 后出现 `multiple definition`

### 问题描述
- 在 `runtime_utest_task_v201` 等目标上，出现：
  - `multiple definition of CondStreamActive/CondStreamSwitchEx/...`
- 冲突对象：
  - `cond_david.cc`（真实实现）
  - `cond_launch_stub.cc`（stub 实现）

### 原因分析
- `runtime_ut_stub_static_lib` 被多个目标复用。
- 某些目标已经链接了 `cond_david.cc`，stub 中同名符号又是强符号，触发重定义。

### 解决方案
- 将 `tests/ut/runtime/runtime/stub/cond_launch_stub.cc` 中这些兜底函数改为 `weak` 符号：
  - `__attribute__((weak))`
- 机制：
  - 有真实实现时优先使用真实实现；
  - 无真实实现时才回退到 stub。
- 结果：消除重定义，同时保留兜底能力。

---

## 当前结论
- 已修复确定性问题（崩溃、链接失败、重定义）。
- 全量命令在“构建阶段”已可成功执行；若运行阶段还有失败，需按基线策略重跑多次区分偶现与新增问题。
