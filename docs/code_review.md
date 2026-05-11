# 代码检视报告

## 1. 检视范围

本次检视覆盖新增符号接口功能的完整实现，包括以下修改文件：

### 新增文件
| 文件路径 | 功能说明 |
|---------|---------|
| `src/runtime/core/inc/symbol/symbol_table.hpp` | 符号表管理类头文件 |
| `src/runtime/core/src/symbol/symbol_table.cpp` | 符号表管理类实现 |
| `src/inc/runtime/rt_inner_symbols.h` | RT 符号接口头文件 (pkg_inc) |
| `src/runtime/api/api_c_symbol.cc` | RT 符号接口 C 层实现 |
| `src/acl/aclrt_impl/symbol.cpp` | ACL 符号接口实现 |

### 修改文件
| 文件路径 | 修改内容 |
|---------|---------|
| `include/external/acl/error_codes/rt_error_codes.h` | 新增 `ACL_ERROR_RT_INVALID_SYMBOL` (107041) |
| `include/external/acl/acl_rt.h` | 新增 6 个 ACL 接口声明 |
| `src/runtime/core/inc/common/internal_error_define.hpp` | 新增 `RT_ERROR_INVALID_SYMBOL` (0x07090008) |
| `src/runtime/core/src/common/errcode_manage.cc` | 新增错误码映射 |
| `src/runtime/core/src/api_impl/api_impl.cc` | 删除冗余的符号表清理（已移至 Program析构） |
| `src/runtime/core/src/kernel/program.cc` | Program::~Program 添加符号表清理 |
| `src/acl/aclrt_impl/acl_rt_wrapper.h` | 注册新接口到 wrapper |
| `src/acl/common/prof_reporter.h` | 新增 profiling 枚举值 |
| `src/runtime/api/api_c_tiny_stub.cc` | 新增 stub 实现 |
| `src/runtime/cmake/runtime.cmake` | 添加新源文件 |
| `src/acl/aclrt_impl/CMakeLists.txt` | 添加 symbol.cpp |

## 2. 总体结论

**有条件通过**

代码整体结构合理，符合现有代码风格，错误码转换机制正确实现。待确认项：
1. 需实际编译验证确认无语法错误
2. 需补充单元测试
3. 需更新 API 文档

## 3. 问题清单

### 3.1 规范性问题

| 问题级别 | 问题位置 | 问题描述 | 修改建议 | 是否需补 UT |
|---------|---------|---------|---------|-----------|
| 低 | symbol_table.cpp:11 | Copyright 年份使用 2025（当前年份） | 无需修改，符合规范 | 否 |
| 低 | symbol.cpp:11 | Copyright 年份使用 2025 | 无需修改，符合规范 | 否 |

### 3.2 合理性问题

| 问题级别 | 问题位置 | 问题描述 | 修改建议 | 是否需补 UT |
|---------|---------|---------|---------|-----------|
| 低 | symbol_table.cpp:Register | 符号重复注册时仅打印 warning | 符合需求，无需修改 | 否 |
| 低 | symbol.cpp:MemcpyKindTranslate | 复制了 memory.cpp 中的同名函数 | 可考虑提取公共函数，但当前不影响功能 | 否 |

### 3.3 功能性问题

| 问题级别 | 问题位置 | 问题描述 | 修改建议 | 是否需补 UT |
|---------|---------|---------|---------|-----------|
| 无 | - | 无功能性问题 | - | - |

### 3.4 错误码转换设计（已优化）

错误码采用分层转换机制，符合项目规范：

| 层级 | 错误码 | 转换方式 |
|-----|--------|---------|
| RT 内部层 | `RT_ERROR_INVALID_SYMBOL` (0x07090008) | SymbolTable 返回 |
| RT API 层 | `ACL_ERROR_RT_INVALID_SYMBOL` (107041) | `GetRtExtErrCodeAndSetGlobalErr` 转换 |
| ACL impl 层 | 直接返回 | `ACL_GET_ERRCODE_RTS` |

## 4. 单元测试补充建议

需要新增以下 UT 测试文件：

### 4.1 ACL 层 UT

**文件**: `tests/ut/acl/testcase/acl_symbol_unittest.cpp`

需覆盖场景：
- `aclrtGetSymbolAddress`: 正常路径、参数非法、符号未找到
- `aclrtGetSymbolSize`: 正常路径、参数非法、符号未找到
- `aclrtMemcpyFromSymbol`: 正常路径、参数非法、offset 越界、kind 非法
- `aclrtMemcpyFromSymbolAsync`: 正常路径、stream 为空
- `aclrtMemcpyToSymbol`: 正常路径、参数非法、offset 越界
- `aclrtMemcpyToSymbolAsync`: 正常路径、stream 为空

**Mock 设计**：rtSymbolLookup mock 返回 `ACL_ERROR_RT_INVALID_SYMBOL`

### 4.2 RT 层 UT

**文件**: `tests/ut/runtime/runtime/test/symbol/symbol_table_test.cpp`

需覆盖场景：
- `SymbolTable::Register`: 正常注册、重复注册、参数非法
- `SymbolTable::Lookup`: 正常查找、符号不存在
- `SymbolTable::GetDeviceAddress`: 正常获取、deviceId 有效
- `SymbolTable::GetSize`: 正常获取
- `SymbolTable::RemoveByBinHandle`: 正常清理、清理后查找失败
- `rtRegisterVariable`: 正常调用
- `rtSymbolLookup`: 正常调用、符号不存在

### 4.3 错误码兼容性测试

**文件**: `tests/ut/acl/testcase/compatibility/enum_check.cpp`

需新增：
- `ACL_ERROR_RT_INVALID_SYMBOL` 枚举值校验（值为 107041）

## 5. 代码质量评估

### 5.1 分层设计

| 层级 | 评估 | 说明 |
|-----|-----|-----|
| ACL 对外层 | 符合现有模式 | 接口声明、wrapper 注册、profiling 枚举均符合规范 |
| ACL impl 层 | 符合现有模式 | 参数校验、RT 调用、错误处理均符合规范 |
| RT 层 | 符合现有模式 | 符号表管理类设计合理，接口定义清晰 |
| 错误码 | 符合规范 | 编号分配合理，映射关系正确 |

### 5.2 代码风格

| 维度 | 评估 | 说明 |
|-----|-----|-----|
| 命名规范 | 符合 | 函数名、变量名均遵循项目规范 |
| 注释 | 符合 | 对外接口有完整注释，内部函数有必要注释 |
| 日志 | 符合 | 使用 RT_LOG 系列，错误有明确描述 |
| 错误处理 | 符合 | 使用 ACL_REQUIRES_* 和 RT_ERROR 系列宏 |

### 5.3 设计亮点

1. 符号表采用单例模式，避免全局变量直接暴露
2. 符号注册时机灵活，支持 lazy load 场景
3. Program 卸载时自动清理符号表，避免 UAF 问题
4. 接口完全对标 CUDA API，参数和行为一致

## 6. 后续动作建议

| 序号 | 动作 | 优先级 | 说明 |
|-----|-----|-------|-----|
| 1 | 编译验证 | 高 | 运行 `bash build.sh` 确认无语法错误 |
| 2 | UT 编写 | 高 | 添加 ACL 和 RT 层单元测试 |
| 3 | UT 编译验证 | 高 | 运行 UT 编译和测试 |
| 4 | API 文档更新 | 中 | 更新 docs/03_api_ref/ 目录下的 API 文档 |
| 5 | 格式化检查 | 低 | 运行 clang-format 检查代码格式 |

## 7. 修改文件清单

### 7.1 完整文件清单

**新增文件 (5)**:
1. `src/runtime/core/inc/symbol/symbol_table.hpp`
2. `src/runtime/core/src/symbol/symbol_table.cpp`
3. `src/inc/runtime/rt_inner_symbols.h`
4. `src/runtime/api/api_c_symbol.cc`
5. `src/acl/aclrt_impl/symbol.cpp`

**修改文件 (12)**:
1. `include/external/acl/error_codes/rt_error_codes.h`
2. `include/external/acl/acl_base_rt.h`
3. `include/external/acl/acl_rt.h`
4. `src/runtime/core/inc/common/internal_error_define.hpp`
5. `src/runtime/core/src/common/errcode_manage.cc`
6. `src/runtime/core/src/api_impl/api_impl.cc`
7. `src/runtime/core/src/kernel/program.cc`
8. `src/acl/aclrt_impl/acl_rt_wrapper.h`
9. `src/acl/common/prof_reporter.h`
10. `src/runtime/api/api_c_tiny_stub.cc`
11. `src/runtime/cmake/runtime.cmake`
12. `src/acl/aclrt_impl/CMakeLists.txt`