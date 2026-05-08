# Skill: cxx-api-wrapper

# C++ API 封装整改 Skill

此技能提供 C 接口到 C++ 模板接口封装的完整整改流程。

## 适用场景

当需要将 C 接口（如 `aclrtHostUnregister(void *ptr)`）整改为 C++ 模板接口（如 `aclrtHostUnregister(T *ptr)`）时使用此技能。

**触发关键词**：
- C++ API 封装、C 接口整改、模板封装
- 类型安全封装、API wrapper
- issue 中提到 C→C++ 映射表

---

## 一、Issue 规范概览

**目标**：将 C 接口整改为 C++ 模板接口，提供类型安全的封装

**典型映射**：
| 原 C 接口 | C++ 模板接口 |
|-----------|--------------|
| `aclrtHostUnregister(void *ptr)` | `aclrtHostUnregister(T *ptr)` |
| `aclrtHostRegister(void *ptr, ...)` | `aclrtHostRegister(T *ptr, ...)` |

---

## 二、完整工作流程

### 阶段 1：需求分析

```
┌─────────────────────────────────────────────────────┐
│ 1. 查看 issue 规范                                   │
│    → 明确 C→C++ 接口映射表                           │
│    → 确认整改范围（哪些 API 需要封装）               │
├─────────────────────────────────────────────────────┤
│ 2. 定位目标文件                                      │
│    → 头文件：include/external/acl/acl_rt.h          │
│    → UT 测试：tests/ut/acl/testcase/xxx_unittest.cpp│
├─────────────────────────────────────────────────────┤
│ 3. 分析原有实现                                      │
│    → 原 C 函数的位置和签名                           │
│    → 原有 UT 测试的期望值和 mock 设置                │
│    → ACL_FUNC_VISIBILITY 的使用规范                 │
└─────────────────────────────────────────────────────┘
```

### 阶段 2：代码实现

```
┌─────────────────────────────────────────────────────┐
│ 模板封装代码结构：                                   │
│                                                     │
│ // extern "C" 块结束                                │
│ #ifdef __cplusplus                                  │
│ }                                                   │
│                                                     │
│ // ⚠️ 模板必须在 extern "C" 外                      │
│ template <typename T>                               │
│ static inline aclError aclrtXXX(T *ptr)             │
│ {                                                   │
│     // ⚠️ 使用 :: 前缀避免递归                      │
│     return ::aclrtXXX(static_cast<void *>(ptr));    │
│ }                                                   │
│                                                     │
│ #endif                                              │
└─────────────────────────────────────────────────────┘
```

**关键点清单**：

| 检查项 | 错误示例 | 正确示例 |
|--------|----------|----------|
| extern "C" 位置 | 模板在 extern "C" 内 | 模板在 extern "C" **外** |
| 函数调用前缀 | `aclrtXXX(...)` 递归调用自身 | `::aclrtXXX(...)` 调用全局 C 函数 |
| inline 关键字 | `__inline__` (GCC 扩展) | `inline` (C++ 标准，跨平台) |
| static 关键字 | 不加 static | 加 static 防止符号冲突 |

### 阶段 3：UT 测试追加

```
┌─────────────────────────────────────────────────────┐
│ UT 测试追加位置：现有测试文件末尾                    │
│                                                     │
│ 参考: 原有测试的期望值                               │
│ ├── aclrtHostUnregister_succ → ACL_SUCCESS         │
│ ├── aclrtHostUnregister_failed01 →                 │
│ │   nullptr → ACL_ERROR_INVALID_PARAM              │
│ └─────────────────────────────────────────────────────┤
│                                                     │
│ 测试用例模板：                                       │
│ TEST_F(UTEST_ACL_Runtime, aclrtXXXCxxTest)         │
│ {                                                   │
│     int *intPtr = reinterpret_cast<int *>(0x1000); │
│     EXPECT_EQ(aclrtXXX(intPtr), ACL_SUCCESS);      │
│                                                     │
│     // 测试不同类型                                  │
│     float *floatPtr = ...;                          │
│     char *charPtr = ...;                            │
│     CustomStruct *structPtr = ...;                  │
│                                                     │
│     // 测试 nullptr（参考原测试期望值）              │
│     int *nullPtr = nullptr;                         │
│     EXPECT_EQ(aclrtXXX(nullPtr), ...);              │
│ }                                                   │
└─────────────────────────────────────────────────────┘
```

**⚠️ 重要：UT 期望值必须参考原有测试行为**

### 阶段 4：提交规范

```bash
# 单笔提交流程

# 1. 如果已有多笔提交，合并
git reset --soft HEAD~N     # N = 提交数量

# 2. 重新提交
git add -A
git commit -m "feat: 添加 aclrtXXX C++ 模板封装(#issue号)"

# 3. 强推
git push --force

# 结果：PR 中只有一笔干净的提交
```

---

## 三、常见陷阱与解决方案

| 陷阱 | 现象 | 原因 | 解决方案 |
|------|------|------|----------|
| extern "C" 错误 | 编译失败 | C++ 模板不能用 C linkage | 模板放在 extern "C" 块**外** |
| 递归调用 | 无限循环/链接错误 | 模板调用同名函数调到自己 | 用 `::` 调用全局 C 函数 |
| 跨平台失败 | Windows 编译失败 | `__inline__` 是 GCC 扩展 | 用 C++ 标准关键字 `inline` |
| UT 失败 | 测试期望值不匹配 | 未参考原有测试行为 | 查看原 C 函数的 UT 期望值 |
| ACL_FUNC_VISIBILITY | 是否需要加？ | 模板是 inline 函数 | **不需要**，inline 函数编译时展开 |
| 多笔提交 | PR 有多笔提交 | 分步修改分步提交 | `git reset --soft` 合并 |

---

## 四、代码模板（完整版）

```cpp
// ========== 在 extern "C" 块结束后添加 ==========

#ifdef __cplusplus
}

// 单参数模板
template <typename T>
static inline aclError aclrtHostUnregister(T *ptr)
{
    return ::aclrtHostUnregister(static_cast<void *>(ptr));
}

// 多参数模板（如需支持）
template <typename T>
static inline aclError aclrtHostRegister(T *ptr, uint64_t size, 
                                         aclrtHostRegisterType type, 
                                         void **devPtr)
{
    return ::aclrtHostRegister(static_cast<void *>(ptr), size, type, devPtr);
}

#endif
```

---

## 五、执行检查清单

```
□ Issue 规范已理解（C→C++ 映射表）
□ 目标 API 在头文件位置已定位
□ 原 C 函数 UT 测试期望值已查看
□ 模板代码位置：extern "C" 外、#endif 前
□ 调用使用 :: 前缀避免递归
□ 使用 inline（非 __inline__）跨平台兼容
□ UT 测试追加到现有文件末尾
□ UT 期望值与原 C 函数行为一致
□ 所有改动合并为单笔提交
□ push --force 到远程分支
```

---

## 六、核心原则

1. **位置正确** - 模板在 extern "C" 外
2. **调用正确** - `::` 前缀避免递归
3. **语法正确** - `inline` 跨平台兼容
4. **测试正确** - 参考原有 UT 期望值
5. **提交正确** - 单笔提交，干净 PR

---

## 七、相关资源

- 头文件位置：`include/external/acl/acl_rt.h`
- UT 测试位置：`tests/ut/acl/testcase/acl_runtime_unittest.cpp`
- ACL_FUNC_VISIBILITY 定义：`include/external/acl/acl_base_rt.h`