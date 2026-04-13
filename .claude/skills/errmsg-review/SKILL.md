# errmsg 整改检视 Skill

## 背景

CANN异常场景下返回的Error Msg信息内容可读性较差，导致用户难以理解，需要对返回的错误信息进行优化。本skill用于检视errmsg整改的代码质量。

参考文档：`M:\runtimecode\runtime\docs\docs\error_message_rectification_requirements.md`

## 错误码定义

ACL用户错误码定义在 `src/dfx/error_manager/error_code.json`，包括：
- EH0001：兜底错误码
- EH0002/EH0008：空指针错误
- EH0003：路径无效
- EH0004：文件无效
- EH0005：AIPP无效
- EH0006：特性不支持（简单场景）
- EH0007：参数值无效
- EH0009：参数非法（带原因）
- EH0010：内存分配失败
- EH0011：系统/设备不支持
- EH0012：执行失败不支持
- EH0013：参数非法（无值）
- EH0014：安全函数失败

常量定义在 `src/acl/common/log_inner.h`：
```cpp
constexpr const char_t *const INVALID_PARAM_MSG = "EH0001";
constexpr const char_t *const INVALID_NULL_POINTER_MSG = "EH0002";
constexpr const char_t *const INVALID_PATH_MSG = "EH0003";
constexpr const char_t *const INVALID_FILE_MSG = "EH0004";
constexpr const char_t *const INVALID_AIPP_MSG = "EH0005";
constexpr const char_t *const UNSUPPORTED_FEATURE_MSG = "EH0006";
constexpr const char_t *const INVALID_VALUE_MSG = "EH0007";
constexpr const char_t *const NULL_POINTER_FUNC_MSG = "EH0008";
constexpr const char_t *const INVALID_PARAM_REASON_MSG = "EH0009";
constexpr const char_t *const ALLOC_MEMORY_FAILED_MSG = "EH0010";
constexpr const char_t *const UNSUPPORTED_SYSTEM_MSG = "EH0011";
constexpr const char_t *const UNSUPPORTED_EXEC_MSG = "EH0012";
constexpr const char_t *const INVALID_PARAM_NO_VALUE_MSG = "EH0013";
constexpr const char_t *const SAFE_FUNC_FAILED_MSG = "EH0014";
```

## 检视要点

### 1. error_code.json 检查

检查 `src/dfx/error_manager/error_code.json` 中错误码定义：

- **格式一致性**：检查JSON缩进是否一致（使用双空格）
- **字段完整性**：每个错误码应有 errClass、errTitle、ErrCode、ErrMessage、Arglist，以及 suggestion（含 Possible Cause 和 Solution）
- **ErrMessage 格式**：参数占位符 `%s` 数量应与 Arglist 参数数量一致

示例问题：
```json
// 错误：缩进不一致，缺少suggestion字段
{
"errClass": "ACL Errors",
"errTitle": "Invalid_Argument",
"ErrCode": "EH0014",
"ErrMessage": "...",
"Arglist": "..."
},
```

### 2. 宏定义检查

检查 `src/acl/common/log_inner.h` 中的宏定义：

#### 2.1 格式化字符串类型匹配

检查 printf 格式化字符串与参数类型是否匹配：

| 格式 | 适用类型 |
|------|---------|
| `%lu` | unsigned long |
| `%lld` | long long（推荐通用整数） |
| `%zu` | size_t |
| `%u` | uint32_t |
| `%d` | int32_t |

**推荐做法**：对于通用整数参数，使用 `%lld` + `static_cast<long long>()`

示例问题：
```cpp
// 错误：%lu 期望 unsigned long，但 expect 可能是其他类型
ACL_LOG_ERROR("... must be %lu", #param, expect);

// 修复：
ACL_LOG_ERROR("... must be %lld", #param, static_cast<long long>(expect));
```

#### 2.2 参数名传递

检查宏中参数名是否正确传递：

```cpp
// 错误：硬编码 "param"，无法显示实际参数名
std::vector<const char *>({__func__, std::to_string(param).c_str(), "param", errMsg.c_str()});

// 修复：使用 #param 实现参数名字符串化
std::vector<const char *>({__func__, std::to_string(param).c_str(), #param, errMsg.c_str()});
```

#### 2.3 返回值类型匹配

检查宏返回值与函数返回类型是否匹配：

```cpp
// 问题：aclError 是 int，ACL_ERROR_INVALID_EXCEPTION_INFO 是 uint32_t
aclError func(...) {
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, ACL_ERROR_INVALID_EXCEPTION_INFO); // 类型不匹配
}

// 修复：
ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
```

### 3. 宏调用点检查

检查代码中宏调用是否正确：

#### 3.1 ACL_REQUIRES_POSITIVE_REPORT

- 所有调用点函数返回类型应为 `aclError`
- 宏返回 `ACL_ERROR_INVALID_PARAM`

#### 3.2 ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT

- 第二个参数 `ret` 的类型应与函数返回类型一致
- 注意 `uint32_t` 与 `aclError(int)` 的类型差异

#### 3.3 ACL_CHECK_INVALID_PARAM_WITH_REASON / ACL_CHECK_INVALID_PARAM_WITH_REASON_RET

- `condition` 为 true 时触发错误（语义正确）
- `param` 必须是数值类型（用于 std::to_string）
- `reason` 应为固定字符串或已构建的 errMsg

#### 3.4 ACL_CHECK_RESERVED_PARAM_REPORT / ACL_CHECK_PARAM_WITH_EXPECT_REPORT

- expect 参数类型应与格式化字符串匹配
- 使用 `%lld` + `static_cast<long long>()` 保证通用性

#### 3.5 ACL_CHECK_INVALID_VALUE_WITH_EXPECT

- `condition` 为**期望条件**（满足则通过），与 `ACL_CHECK_INVALID_PARAM_WITH_REASON` 相反
- 用于检查参数值范围合法性

### 4. ReportInputError 调用检查

检查直接调用 `ReportInputError` 的场景：

#### 4.1 参数数量匹配

检查参数数量与 ErrMessage 中 `%s` 占位符数量是否一致：

```cpp
// 错误：EH0009 需要4个参数，但传了5个
acl::AclErrorLogManager::ReportInputError("EH0009",
    std::vector<const char *>({"func", "value", "param", "reason"}),
    std::vector<const char *>({__func__, std::to_string(index).c_str(), "index", "", errMsg.c_str()})); // 多了空字符串

// 修复：删除多余参数
std::vector<const char *>({__func__, std::to_string(index).c_str(), "index", errMsg.c_str()});
```

#### 4.2 可用宏替换的场景

优先使用宏替换直接调用：

| 场景 | 可用宏 |
|------|--------|
| 简单条件判断 + 固定reason | ACL_CHECK_INVALID_PARAM_WITH_REASON |
| 参数值范围检查 | ACL_CHECK_INVALID_VALUE_WITH_EXPECT |
| 内存分配失败 | ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT |
| 保留参数检查 | ACL_CHECK_RESERVED_PARAM_REPORT |
| 参数等于特定值 | ACL_CHECK_PARAM_WITH_EXPECT_REPORT |

**不可替换的场景**：
- else/default 分支（需反转条件）
- 使用函数获取枚举描述（如 GetDataTypeDesc）
- FormatStr 动态拼接 reason
- 返回非 ACL_ERROR_INVALID_PARAM（如 ACL_ERROR_FEATURE_UNSUPPORTED）

### 5. 硬编码错误码检查

检查代码中是否使用硬编码错误码字符串：

```cpp
// 错误：硬编码 "EH0007"
acl::AclErrorLogManager::ReportInputError("EH0007", ...);

// 修复：使用常量
acl::AclErrorLogManager::ReportInputError(acl::INVALID_VALUE_MSG, ...);
```

**替换对照表**：
| 硬编码 | 常量 |
|--------|------|
| "EH0001" | acl::INVALID_PARAM_MSG |
| "EH0002" | acl::INVALID_NULL_POINTER_MSG |
| "EH0003" | acl::INVALID_PATH_MSG |
| "EH0004" | acl::INVALID_FILE_MSG |
| "EH0005" | acl::INVALID_AIPP_MSG |
| "EH0006" | acl::UNSUPPORTED_FEATURE_MSG |
| "EH0007" | acl::INVALID_VALUE_MSG |
| "EH0008" | acl::NULL_POINTER_FUNC_MSG |
| "EH0009" | acl::INVALID_PARAM_REASON_MSG |
| "EH0010" | acl::ALLOC_MEMORY_FAILED_MSG |
| "EH0011" | acl::UNSUPPORTED_SYSTEM_MSG |
| "EH0012" | acl::UNSUPPORTED_EXEC_MSG |
| "EH0013" | acl::INVALID_PARAM_NO_VALUE_MSG |
| "EH0014" | acl::SAFE_FUNC_FAILED_MSG |

注意：EH1007 等非标准错误码不在 log_inner.h 定义范围内。

### 6. 文档一致性检查

检查 `docs/docs/error_message_rectification_requirements.md` 与 `error_code.json` 是否一致：

- ErrMessage 格式应一致
- 参数说明应匹配

## 检视流程

1. **检查 error_code.json**
   - 验证 JSON 格式和字段完整性
   - 检查参数占位符数量匹配

2. **检查 log_inner.h 宏定义**
   - 验证格式化字符串类型匹配
   - 检查参数名传递是否使用字符串化操作符

3. **搜索硬编码错误码**
   ```bash
   grep -rn 'ReportInputError("EH0' src/acl
   ```

4. **检查宏调用点**
   - 验证返回值类型匹配
   - 验证参数类型匹配

5. **识别可替换场景**
   - 分析 ReportInputError 直接调用是否可用宏替换
   - 注意不可替换的特殊场景

6. **整改并验证**
   - 应用修复
   - 验证不删除 TODO 注释

## 整改原则

1. **不修改返回值与业务逻辑**
2. **不删除 TODO 注释**
3. **优先使用专用宏**
4. **使用常量替代硬编码**
5. **类型匹配优先考虑通用性（%lld + long long）**

## 相关文件

- `src/dfx/error_manager/error_code.json`：错误码定义
- `src/acl/common/log_inner.h`：宏定义和常量定义
- `docs/docs/error_message_rectification_requirements.md`：整改规范文档