# UT 编译报错分析报告

## 1. 报错信息

```
api_impl.cc.o: in function `cce::runtime::ApiImpl::GetErrorVerbose(unsigned int, rtErrorInfo*)':
api_impl.cc:8509: undefined reference to `cce::runtime::GetMemUceInfoProc(unsigned int, rtErrorInfo*)'
```

## 2. 问题根因

`GetMemUceInfoProc` 和 `MemUceErrorResume` 函数定义在 `src/runtime/core/src/dfx/fast_recover.cc` 中，但 UT 编译时链接不到该目标文件。

### 2.1 函数定义位置
- 文件：`src/runtime/core/src/dfx/fast_recover.cc`
- 行号：276-336

### 2.2 头文件声明
- 文件：`src/runtime/core/inc_c/fast_recover.hpp`
- 行号：23-24

```cpp
rtError_t GetMemUceInfoProc(const uint32_t deviceId, rtErrorInfo * const errorInfo);
rtError_t MemUceErrorResume(Device * const dev, const uint32_t deviceId, const rtErrorInfo * const errorInfo);
```

## 3. 现有 CMakeLists.txt 配置

### 3.1 主测试 CMakeLists.txt（已包含）
```
tests/ut/runtime/runtime/CMakeLists.txt:158
```
该文件已配置 `fast_recover.cc` 参与编译。

### 3.2 910B 平台 CMakeLists.txt
```
tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt:291
```

## 4. 问题分析

报错显示 `tiny_stub` 版本的 UT 编译没有链接 `fast_recover.cc` 目标文件。需要在对应平台的 CMakeLists.txt 中添加该源文件。

## 5. 解决方案

### 5.1 方案一：添加到 tiny_stub 的 CMakeLists.txt

查找 tiny_stub 对应的配置文件，添加 `fast_recover.cc`:

```cmake
# 在 tests/ut/runtime/runtime/test/ 目录下的 tiny_stub CMakeLists.txt 中添加
${TOP_DIR}/src/runtime/core/src/dfx/fast_recover.cc
```

### 5.2 方案二：Mock 掉 GetMemUceInfoProc 和 MemUceErrorResume

在 UT 测试代码中直接 Mock 这两个函数，不依赖实际链接：

```cpp
// 在测试文件中添加 Mock
MOCKER_CPP(&GetMemUceInfoProc).stubs().will(returnValue(RT_ERROR_NONE));
MOCKER_CPP(&MemUceErrorResume).stubs().will(returnValue(RT_ERROR_NONE));
```

### 5.3 方案三：使用外部链接（推荐）

如果 `fast_recover.cc` 无法添加到 tiny_stub 链接，需要确保在链接阶段能找到该符号。建议检查主测试构建脚本是否正确配置了所有依赖。

## 6. 下一步行动

1. 确认 tiny_stub 测试的 CMakeLists.txt 位置
2. 添加 `fast_recover.cc` 到链接列表，或
3. 在 UT 测试代码中通过 `MOCKER_CPP` 注入 Mock 函数

## 7. 推荐修改

### 7.1 方案一：添加到 runtimeut_src_list（推荐 - 一劳永逸）

在 `tests/ut/runtime/runtime/CMakeLists.txt` 的 `runtimeut_src_list` 列表（第398行开始）中添加 `fast_recover.cc`。

该列表被以下测试目标使用：
- `runtimeut_camodel_src_static_lib` → `runtime_utest_camodel`
- `runtimeut_src_static_lib` → `runtime_utest_api_others`

修改位置：`tests/ut/runtime/runtime/CMakeLists.txt` 第 430 行 `raw_device_res.cc` 附近添加：

```cmake
    ${TOP_DIR}/src/runtime/core/src/device/raw_device_res.cc
    ${TOP_DIR}/src/runtime/core/src/dfx/fast_recover.cc    # 新增
```

### 7.2 方案二：添加到 tiny_stub CMakeLists.txt（单独修复）

在 `tests/ut/runtime/runtime/CMakeLists.txt` 的 `runtimeut_src_tiny_include_list` 列表（第 364-387 行）中添加：

```cmake
    ${TOP_DIR}/src/runtime/core/src/dfx/fast_recover.cc    # 新增
```

### 7.3 方案三：使用 Mock 函数

在 UT 测试代码中注入 Mock：

```cpp
// 在测试文件顶部添加 extern 声明
extern "C" {
    rtError_t GetMemUceInfoProc(const uint32_t deviceId, rtErrorInfo * const errorInfo);
    rtError_t MemUceErrorResume(Device * const dev, const uint32_t deviceId, const rtErrorInfo * const errorInfo);
}
```

## 8. CMake 配置分析详情

### 8.1 现有配置情况

| CMake 变量 | 行号 | 包含 fast_recover.cc | 使用者 |
|-----------|------|---------------------|--------|
| `runtimeut_src_david_series_common_c_list` | 147-171 | ✅ 第158行 | david 系列 |
| `runtimeut_src_tiny_include_list` | 364-387 | ✅ 第368行 | tiny_stub |
| `runtimeut_src_list` | 398-440+ | ❌ 未包含 | camodel, api_others |

### 8.2 受影响的测试目标

| 测试目标 | 使用的库 | 是否报错 |
|---------|---------|---------|
| `runtime_utest_camodel` | `runtimeut_camodel_src_static_lib` | ✅ 报错 |
| `runtime_utest_api_others` | `runtimeut_src_static_lib` | ✅ 报错 |
| `runtime_utest_tiny_stub` | `runtimeut_src_tiny_include_list` | ✅ 已包含 |
| `runtime_utest` | `runtimeut_src_david_series_common_c_list` | ✅ 已包含 |

### 8.3 问题根因

`runtimeut_src_list` 是 `runtimeut_camodel_src_static_lib` 和 `runtimeut_src_static_lib` 的基础源文件列表，但该列表缺少 `fast_recover.cc`，导致依赖该函数的 `api_impl.cc` 链接失败。

## 9. 涉及文件清单

| 文件 | 操作 |
|------|------|
| `tests/ut/runtime/runtime/CMakeLists.txt` | 在 `runtimeut_src_list` 中添加 `fast_recover.cc` |
| `src/runtime/core/src/dfx/fast_recover.cc` | 无需修改（已存在） |
| `src/runtime/core/inc_c/fast_recover.hpp` | 无需修改（已存在） |