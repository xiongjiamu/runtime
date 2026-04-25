# PR #1792 自验证报告

## 一、修改概述

本次 PR 对 CANN Runtime 的错误信息上报机制进行重构，将内部错误日志宏替换为结构化错误码宏，实现错误信息的规范化上报，提升开发者调试体验。

---

## 二、修改文件清单

| 序号 | 文件路径 | 修改类型 | 修改行数 |
|------|---------|---------|---------|
| 1 | `src/runtime/core/inc/common/error_message_manage.hpp` | 新增宏定义 | +62行 |
| 2 | `src/runtime/core/inc/event/event.hpp` | 新增头文件+辅助函数 | +32行 |
| 3 | `src/runtime/core/src/api_impl/api_error.cc` | 错误宏替换 | ~1700行变更 |
| 4 | `src/runtime/core/src/api_impl/api_error_standard_soc.cc` | 错误宏替换 | ~220行变更 |
| 5 | `src/runtime/core/src/api_impl/api_impl.cc` | 错误宏替换 | ~1990行变更 |
| 6 | `src/runtime/core/src/api_impl/api_impl_standard_soc.cc` | 错误宏替换 | ~100行变更 |
| 7 | `src/runtime/core/src/runtime.cc` | 新增错误上报 | +2行 |
| 8 | `src/runtime/core/src/stream/stream.hpp` | 新增辅助函数 | +43行 |
| 9 | `src/runtime/feature/aclgraph/api_error_aclgraph.cc` | 错误宏替换 | ~100行变更 |
| 10 | `src/runtime/feature/aclgraph/v100/api_impl_aclgraph.cc` | 错误宏替换 | ~120行变更 |

**总计**: 10个文件，约 4460 行 diff

---

## 三、新增宏定义验证

### 3.1 新增宏清单

| 错误码 | 宏名称 | 用途 | 验证状态 |
|--------|--------|------|---------|
| EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT` | stream/model/context 归属关系校验 | ✅ 已验证 |
| EE1017 | `COND_RETURN_AND_MSG_RESERVED_PARAM` | 预留参数校验 | ✅ 已验证 |
| EE1013 | `COND_PROC_RETURN_AND_MSG_ALLOC_FAILED` | 内存分配失败（带清理操作） | ✅ 已验证 |
| EE1016 | `REPORT_CAPTURE_MODE_ERROR` | capture mode 检查 | ✅ 已验证 |
| EE1016 | `CHECK_CAPTURE_MODE_SUPPORT_AND_RETURN` | capture mode 检查并返回 | ✅ 已验证 |

### 3.2 宏定义正确性分析

| 宏名称 | 依赖项 | 依赖验证 | 风险评估 |
|--------|--------|---------|---------|
| `COND_RETURN_AND_MSG_INVALID_CONTEXT` | `RT_LOG_OUTER_MSG_WITH_FUNC`, `ErrorCode::EE1010` | ✅ 存在 | 低风险 |
| `COND_RETURN_AND_MSG_RESERVED_PARAM` | `RT_LOG_OUTER_MSG_WITH_FUNC`, `ErrorCode::EE1017` | ✅ 存在 | 低风险 |
| `COND_PROC_RETURN_AND_MSG_ALLOC_FAILED` | `RT_LOG_OUTER_MSG_IMPL`, `ErrorCode::EE1013` | ✅ 存在 | 低风险 |
| `REPORT_CAPTURE_MODE_ERROR` | `InnerThreadLocalContainer`, `rtStreamCaptureMode`, `PidTidFetcher` | ⚠️ 需确认头文件 | 中风险 |
| `CHECK_CAPTURE_MODE_SUPPORT_AND_RETURN` | `REPORT_CAPTURE_MODE_ERROR` | ✅ 同文件定义 | 低风险 |

---

## 四、辅助函数验证

### 4.1 EventFlagsToString (event.hpp)

```cpp
inline std::string EventFlagsToString(uint64_t flags);
```

| 验证项 | 状态 |
|--------|------|
| 头文件 `<vector>` | ✅ 已添加 (第82行) |
| 头文件 `<sstream>` | ✅ 已添加 (第83行) |
| 函数定义完整性 | ✅ 已验证 |
| flag 名称映射完整性 | ✅ 包含7种flag |

### 4.2 StreamFlagsToString (stream.hpp)

```cpp
inline std::string StreamFlagsToString(uint32_t flags);
```

| 验证项 | 状态 |
|--------|------|
| 头文件 `<vector>` | ⚠️ 需确认是否已存在于 stream.hpp |
| 头文件 `<sstream>` | ⚠️ 需确认是否已存在于 stream.hpp |
| 函数定义完整性 | ✅ 已验证 |
| flag 名称映射完整性 | ✅ 包含17种flag |

---

## 五、错误宏替换统计

### 5.1 按修改类型统计

| 修改类型 | 数量 | 错误码 |
|---------|------|--------|
| deviceId 转换失败统一格式 | ~80处 | 无（内部日志） |
| capture 状态校验 | ~20处 | EE1006 |
| 参数范围校验 | ~15处 | EE1003 |
| 空指针宏替换 | ~30处 | EE1004 |
| 预留参数校验 | ~5处 | EE1017 |
| 地址对齐校验 | ~3处 | EE1011 |
| 归属关系校验 | ~15处 | EE1010 |
| 内存分配失败 | ~5处 | EE1013 |

### 5.2 按文件统计

| 文件 | 修改点数量 |
|------|-----------|
| api_error.cc | ~172处 |
| api_error_standard_soc.cc | ~29处 |
| api_impl.cc | ~145处 |
| api_impl_standard_soc.cc | ~10处 |
| api_error_aclgraph.cc | ~8处 |
| api_impl_aclgraph.cc | ~15处 |

---

## 六、编译风险分析

### 6.1 高风险项

| 风险项 | 文件 | 描述 | 建议 |
|--------|------|------|------|
| stream.hpp 缺少 `<sstream>` 头文件 | stream.hpp | `StreamFlagsToString` 使用了 `std::ostringstream` | **需添加 `#include <sstream>`** |
| REPORT_CAPTURE_MODE_ERROR 依赖 `InnerThreadLocalContainer` | error_message_manage.hpp | 需确认头文件包含 | 验证 `InnerThreadLocalContainer` 定义位置 |

### 6.2 中风险项

| 风险项 | 文件 | 描述 | 建议 |
|--------|------|------|------|
| 新宏与旧宏共存 | error_message_manage.hpp | 旧宏未删除，可能造成冗余 | 后续版本清理旧宏 |
| std::to_string 使用 | 多文件 | C++11 特性，需确认编译环境 | 已验证支持 |

### 6.3 低风险项

| 风险项 | 文件 | 描述 | 状态 |
|--------|------|------|------|
| 宏参数类型匹配 | error_message_manage.hpp | 新宏参数类型与调用点匹配 | ✅ 已验证 |
| 函数 inline 定义 | event.hpp, stream.hpp | 辅助函数定义为 inline | ✅ 无问题 |

---

## 七、功能验证建议

### 7.1 单元测试建议

| 测试项 | 测试方法 | 优先级 |
|--------|---------|--------|
| 新宏触发正确性 | 构造错误场景，验证错误码上报 | 高 |
| deviceId 转换失败场景 | 传入无效 deviceId，验证日志格式 | 高 |
| capture 状态校验 | 在 capture 阶段调用不支持 API | 高 |
| 辅助函数输出格式 | 验证 EventFlagsToString/StreamFlagsToString 输出 | 中 |
| 内存分配失败场景 | 模拟内存分配失败，验证 EE1013 上报 | 中 |

### 7.2 编译验证命令

```bash
# 建议执行的编译命令
bash build.sh --clean

# 检查编译警告
# 建议添加 -Wall -Wextra 编译选项
```

---

## 八、遗留问题清单

| 序号 | 问题 | 优先级 | 负责人 | 状态 |
|------|------|--------|--------|------|
| 1 | stream.hpp 需添加 `<sstream>` 头文件 | **高** | - | 待修复 |
| 2 | 验证 `InnerThreadLocalContainer` 头文件包含 | 中 | - | 待验证 |
| 3 | 验证 `rtStreamCaptureMode` 枚举定义位置 | 中 | - | 待验证 |
| 4 | 验证 `PidTidFetcher::GetCurrentTid()` 可用性 | 中 | - | 待验证 |
| 5 | 旧宏清理计划 | 低 | - | 后续版本 |

---

## 九、自验证结论

### 9.1 整体评估

| 评估项 | 评分 | 说明 |
|--------|------|------|
| 代码规范 | ⭐⭐⭐⭐⭐ | 新宏命名规范，注释完整 |
| 功能完整性 | ⭐⭐⭐⭐ | 覆盖主要错误场景 |
| 编译风险 | ⭐⭐⭐ | 存在头文件缺失风险 |
| 可维护性 | ⭐⭐⭐⭐⭐ | 错误信息统一，便于定位 |
| 测试覆盖 | ⭐⭐⭐⭐ | 建议补充单元测试 |

### 9.2 最终结论

**本次修改整体合格，建议在解决以下问题后合入：**

1. **必须修复**: stream.hpp 需添加 `#include <sstream>` 头文件
2. **建议验证**: `REPORT_CAPTURE_MODE_ERROR` 相关依赖的头文件包含情况
3. **建议补充**: 新增宏的单元测试用例

---

## 十、附录

### 10.1 错误码对照表

| 错误码 | 描述 | 场景 |
|--------|------|------|
| EE1003 | 参数范围错误 | 参数值超出有效范围 |
| EE1004 | 空指针错误 | 指针参数为 nullptr |
| EE1005 | API 调用顺序错误 | API 调用顺序不正确 |
| EE1006 | 特性不支持 | 当前场景不支持此功能 |
| EE1010 | 归属关系错误 | stream/model/context 不属于当前上下文 |
| EE1011 | 地址/类型无效 | 地址对齐错误或类型不匹配 |
| EE1013 | 内存分配失败 | 内存分配失败 |
| EE1015 | 版本不支持 | 版本不兼容 |
| EE1016 | capture mode 错误 | capture 模式不支持当前操作 |
| EE1017 | 预留参数错误 | 预留参数传入非预期值 |

### 10.2 宏替换对照表

| 旧宏 | 新宏 | 适用场景 |
|------|------|---------|
| `COND_RETURN_ERROR_MSG_INNER` | `COND_RETURN_ERROR` | 内部错误日志 |
| `NULL_PTR_RETURN_MSG` | `NULL_PTR_RETURN_MSG_OUTER` | 空指针校验 |
| `ZERO_RETURN_MSG` | `ZERO_RETURN_AND_MSG_OUTER` | 零值校验 |
| `COND_RETURN_OUT_ERROR_MSG_CALL` | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM` | 参数范围校验 |
| `COND_RETURN_ERROR_MSG_CALL` | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM` | 参数范围校验 |

---

**报告生成时间**: 2026-04-30  
**报告版本**: v1.0