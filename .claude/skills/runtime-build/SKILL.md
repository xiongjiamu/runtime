---
name: runtime-build
description: |
  **必须触发此 skill 的场景**（用户提到以下任何内容时使用）：
  - 编译、build、构建、编译工程、编译代码
  - UT测试、单元测试、ut、UT编译、跑ut、执行ut
  - 测试通过、测试失败、验证编译
---

## Runtime 工程编译指南

### 1. 源码编译

#### 基础编译命令
```bash
bash build.sh --cann_3rd_lib_path=../open_source
```

#### 编译参数说明
- `--cann_3rd_lib_path`: 指定第三方库路径（必需）
- 其他参数可通过 `bash build.sh --help` 查看

#### 编译流程
1. 清理历史构建（可选）：`rm -rf build/ output/`
2. 执行编译命令
3. 检查编译输出，确认无 error

### 2. UT 测试编译与执行

#### UT 编译命令
```bash
# ACL UT 测试
bash tests/build_ut.sh --ut acl --target ascendcl_utest --cann_3rd_lib_path=/home/developer/open_source

# Runtime UT 测试
bash tests/build_ut.sh --ut runtime --target rt_utest_kernel --cann_3rd_lib_path=/home/developer/open_source
```

#### UT 参数说明
- `--ut`: 指定测试模块（acl/runtime）
- `--target`: 指定测试目标文件
- `--cann_3rd_lib_path`: 第三方库路径（使用绝对路径）

#### UT 执行流程
1. 清理历史构建：`rm -rf build/ output/`
2. 执行 UT 编译命令
3. 自动运行测试并显示结果
4. 检查输出中的 `[  PASSED  ]` 确认测试通过

### 3. UT Stub 文件说明

当新增 API 时，需要同步添加 UT stub 函数：

#### 需修改的文件
| 文件 | 添加内容 |
|------|---------|
| `tests/depends/acl_stub.h` | 1. virtual 函数声明<br>2. MOCK_METHOD 定义 |
| `tests/depends/runtime/src/runtime_stub.cpp` | 1. aclStub 类实现<br>2. 全局函数实现 |

#### 添加格式示例（保持原有格式）
```cpp
// acl_stub.h - virtual 声明（在对应位置插入）
virtual rtError_t rtBinaryGetGlobal(const rtBinHandle binHandle, const char_t *name, void **dptr, size_t *size);

// acl_stub.h - MOCK_METHOD（在对应位置插入）
MOCK_METHOD4(rtBinaryGetGlobal, rtError_t(const rtBinHandle binHandle, const char_t *name, void **dptr, size_t *size));

// runtime_stub.cpp - aclStub 实现（在对应位置插入）
rtError_t aclStub::rtBinaryGetGlobal(const rtBinHandle binHandle, const char_t *name, void **dptr, size_t *size)
{
  (void)binHandle;
  (void)name;
  (void)dptr;
  (void)size;
  return RT_ERROR_NONE;
}

// runtime_stub.cpp - 全局函数（在对应位置插入）
rtError_t rtBinaryGetGlobal(const rtBinHandle binHandle, const char_t *name, void **dptr, size_t *size)
{
    return MockFunctionTest::aclStubInstance().rtBinaryGetGlobal(binHandle, name, dptr, size);
}
```

### 4. 重要提醒

1. **不要改变原有格式**：添加 UT stub 时，严格保持文件的缩进、空格、空行等格式
2. **使用 sed 或精确编辑**：避免使用 Edit 工具导致格式变化
3. **第三方库路径**：
   - 源码编译：`../open_source`（相对路径）
   - UT 编译：`/home/developer/open_source`（绝对路径）
4. **编译超时**：源码编译可能需要 5 分钟以上，设置合理的 timeout

### 5. 常见问题

| 问题 | 解决方案 |
|------|---------|
| 链接错误：找不到符号 | 检查 UT stub 是否正确添加 |
| gtest 相关错误 | 确保第三方库路径正确 |
| 格式变化导致代码审查问题 | 使用 `git checkout HEAD -- <file>` 恢复后重新精确修改 |

## 工作流程

```mermaid
graph TD
    A[开始编译] --> B{编译类型}
    B -->|源码编译| C[清理 build/]
    C --> D[执行 build.sh]
    D --> E{编译成功?}
    E -->|是| F[完成]
    E -->|否| G[查看错误日志]
    G --> H[修复问题]
    H --> D
    
    B -->|UT测试| I[清理 build/]
    I --> J[检查 UT stub]
    J --> K{stub缺失?}
    K -->|是| L[添加 UT stub]
    L --> M[执行 build_ut.sh]
    K -->|否| M
    M --> N{测试通过?}
    N -->|是| F
    N -->|否| O[查看失败原因]
    O --> H
```