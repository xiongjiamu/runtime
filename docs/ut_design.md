# 单元测试设计文档

## 1. UT 覆盖场景设计

### 1.1 ACL 层 UT 场景

**测试文件**: `tests/ut/acl/testcase/acl_symbol_unittest.cpp`

| 接口 | 测试场景 | 预期结果 |
|-----|---------|---------|
| `aclrtGetSymbolAddress` | symbol 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolAddress` | devPtr 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolAddress` | 符号未注册 | ACL_ERROR_RT_INVALID_SYMBOL |
| `aclrtGetSymbolAddress` | 正常调用 | ACL_SUCCESS, devPtr 有效 |
| `aclrtGetSymbolSize` | symbol 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolSize` | size 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolSize` | 符号未注册 | ACL_ERROR_RT_INVALID_SYMBOL |
| `aclrtGetSymbolSize` | 正常调用 | ACL_SUCCESS, size 正确 |
| `aclrtMemcpyFromSymbol` | dst 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | symbol 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | count = 0 | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | count > dstMax | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | 符号未注册 | ACL_ERROR_RT_INVALID_SYMBOL |
| `aclrtMemcpyFromSymbol` | offset + count > symbolSize | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | kind 非法 | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | 正常调用 | ACL_SUCCESS |
| `aclrtMemcpyFromSymbolAsync` | stream 为 NULL | ACL_SUCCESS (同步行为) |
| `aclrtMemcpyFromSymbolAsync` | 正常调用 | ACL_SUCCESS |
| `aclrtMemcpyToSymbol` | symbol 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyToSymbol` | src 为 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyToSymbol` | count = 0 | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyToSymbol` | offset + count > symbolSize | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyToSymbol` | kind 非法 | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyToSymbol` | 正常调用 | ACL_SUCCESS |
| `aclrtMemcpyToSymbolAsync` | stream 为 NULL | ACL_SUCCESS (同步行为) |
| `aclrtMemcpyToSymbolAsync` | 正常调用 | ACL_SUCCESS |

### 1.2 RT 层 UT 场景

**测试文件**: `tests/ut/runtime/runtime/test/symbol/symbol_table_test.cpp`

| 接口 | 测试场景 | 预期结果 |
|-----|---------|---------|
| `SymbolTable::Register` | binHandle 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::Register` | hostVar 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::Register` | deviceVarName 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::Register` | 符号在 Program 中不存在 | RT_ERROR_INVALID_SYMBOL |
| `SymbolTable::Register` | 正常注册 | RT_ERROR_NONE |
| `SymbolTable::Register` | 重复注册相同 hostVar | RT_ERROR_NONE (更新) |
| `SymbolTable::Lookup` | hostVar 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::Lookup` | entry 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::Lookup` | 符号不存在 | RT_ERROR_INVALID_SYMBOL |
| `SymbolTable::Lookup` | 正常查找 | RT_ERROR_NONE, entry 有效 |
| `SymbolTable::GetDeviceAddress` | hostVar 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::GetDeviceAddress` | devPtr 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::GetDeviceAddress` | 符号不存在 | RT_ERROR_INVALID_SYMBOL |
| `SymbolTable::GetDeviceAddress` | Program 基地址为 NULL | RT_ERROR_PROGRAM_DATA |
| `SymbolTable::GetDeviceAddress` | 正常调用 | RT_ERROR_NONE, 地址正确 |
| `SymbolTable::GetSize` | hostVar 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::GetSize` | size 为 NULL | RT_ERROR_INVALID_VALUE |
| `SymbolTable::GetSize` | 正常调用 | RT_ERROR_NONE |
| `SymbolTable::RemoveByBinHandle` | binHandle 为 NULL | 无动作 |
| `SymbolTable::RemoveByBinHandle` | 正常清理 | 符号被移除 |
| `SymbolTable::RemoveByBinHandle` | 清理后查找 | RT_ERROR_INVALID_SYMBOL |
| `rtRegisterVariable` | 正常调用 | 无返回值，符号注册成功 |
| `rtRegisterVariable` | reserve 为 NULL | 正常处理 |
| `rtSymbolLookup` | hostVar 为 NULL | RT_ERROR_INVALID_VALUE |
| `rtSymbolLookup` | devPtr 为 NULL | RT_ERROR_INVALID_VALUE |
| `rtSymbolLookup` | size 为 NULL | RT_ERROR_INVALID_VALUE |
| `rtSymbolLookup` | 符号不存在 | RT_ERROR_INVALID_SYMBOL |
| `rtSymbolLookup` | context 为 NULL | RT_ERROR_CONTEXT_NULL |
| `rtSymbolLookup` | 正常调用 | RT_ERROR_NONE |

**注意**：RT 层 UT 测试 `rtSymbolLookup` 时应 mock 返回 RT 内部错误码 `RT_ERROR_INVALID_SYMBOL`，ACL 层 UT 测试应 mock 返回 ACL 外部错误码 `ACL_ERROR_RT_INVALID_SYMBOL`（因为 RT API 层已完成转换）。

### 1.3 错误码兼容性测试

**测试文件**: `tests/ut/acl/testcase/compatibility/enum_check.cpp`

| 错误码 | 测试场景 | 预期结果 |
|-------|---------|---------|
| `ACL_ERROR_RT_INVALID_SYMBOL` | 强制转换测试 | 值为 107041 |

### 1.4 错误码转换机制

RT API 层通过 `GetRtExtErrCodeAndSetGlobalErr` 完成错误码转换，UT 测试分层设计：

| UT 类型 | Mock 返回值 | 预期返回值 | 说明 |
|--------|------------|----------|------|
| RT 层 UT | `RT_ERROR_INVALID_SYMBOL` | - | 测试 SymbolTable 内部逻辑 |
| ACL 层 UT | `ACL_ERROR_RT_INVALID_SYMBOL` | `ACL_ERROR_RT_INVALID_SYMBOL` | 测试 ACL 接口，mock 返回已转换的错误码 |

## 2. 拟修改文件

| 文件 | 用途 |
|-----|-----|
| `tests/ut/acl/testcase/acl_symbol_unittest.cpp` | ACL 符号接口 UT (新增) |
| `tests/ut/runtime/runtime/test/symbol/symbol_table_test.cpp` | RT 符号表 UT (新增) |
| `tests/ut/acl/testcase/compatibility/enum_check.cpp` | 错误码兼容性测试 (修改) |
| `tests/depends/acl_stub.h` | RT 接口 mock (修改) |

## 3. Stub/Mock 设计

### 3.1 ACL Stub 需新增

```cpp
// tests/depends/acl_stub.h
MOCK_METHOD6(rtSymbolLookup, rtError_t(const void *hostVar, void **devPtr, size_t *size));
```

### 3.2 RT Stub 需新增

```cpp
// tests/depends/runtime/src/runtime_stub.cpp
rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size)
{
    (void)hostVar;
    (void)devPtr;
    (void)size;
    return RT_ERROR_NONE;
}
```

## 4. 测试点与实现对应关系

| 实现文件 | 测试文件 | 测试覆盖 |
|---------|---------|---------|
| `symbol.cpp` | `acl_symbol_unittest.cpp` | 所有 ACL 接口 |
| `symbol_table.cpp` | `symbol_table_test.cpp` | SymbolTable 所有方法 |
| `api_c_symbol.cc` | `symbol_table_test.cpp` | rtRegisterVariable, rtSymbolLookup |
| `acl_base_rt.h` | `enum_check.cpp` | ACL_ERROR_RT_INVALID_SYMBOL |
| `rt_error_codes.h` | `enum_check.cpp` | ACL_ERROR_RT_INVALID_SYMBOL |

## 5. 当前 UT 设计确认状态

- [x] UT 设计文档已完成
- [ ] UT 实现待完成
- [ ] UT 编译验证待完成

## 6. 下一步动作

1. 创建 UT 测试文件
2. 修改 stub 文件
3. 运行 UT 编译和测试验证