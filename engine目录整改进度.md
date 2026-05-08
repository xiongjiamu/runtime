# engine 目录整改进度跟踪

## 整改文件清单（共11个文件）

### ✅ 已完成整改（6个）

1. ✅ **engine.cc** - 已整改完成
   - 整改位置：17处
   - 搜索标记：`[ENGINE_ERROR_RECTIFICATION]`
   - 主要问题：用户错误（EE1018/EE1017）、内部错误语法、防御性编程

2. ✅ **engine_factory.cc** - 已整改完成
   - 整改位置：6处
   - 搜索标记：`[ENGINE_ERROR_RECTIFICATION]`
   - 主要问题：
     - Line 20: dev null检查 → 用户错误 EE1004
     - Line 37/45: new失败 → 用户错误 EE1013
     - Line 24/42/48: 内部错误 → 保持不变

3. ✅ **engine_factory_tiny_stub.cc** - 已整改完成
   - 整改位置：3处
   - 搜索标记：`[ENGINE_ERROR_RECTIFICATION]`
   - 主要问题：
     - Line 18: dev null检查 → 用户错误 EE1004
     - Line 23: new失败 → 用户错误 EE1013
     - Line 26: Engine init失败 → 内部错误（保持）

4. ✅ **logger.cc** - 无需整改
   - 整改位置：0处（仅日志，无错误上报）
   - 搜索标记：`[ENGINE_ERROR_RECTIFICATION] 整改总结：本文件无需整改`

5. ✅ **hwts/scheduler.cc** - 无需整改
   - 整改位置：0处（无错误上报宏）
   - 搜索标记：`[ENGINE_ERROR_RECTIFICATION] 整改总结：本文件无需整改`

6. ✅ **hwts/hwts_engine.cc** - 无需整改
   - 整改位置：0处（无错误上报宏）
   - 搜索标记：`[ENGINE_ERROR_RECTIFICATION] 整改总结：本文件无需整改`

---

### ⏳ 待整改文件（5个）

7. ⏳ **stars/stars_engine.cc** - 待整改（高优先级）
   - 预估整改位置：29处
   - 发现的错误上报：
     - `NULL_PTR_RETURN` - 空指针检查
     - `COND_RETURN_ERROR_MSG_INNER` - 内部错误
     - `RT_LOG_INNER_MSG` - 内部错误上报
     - `RT_LOG_CALL_MSG` - 调用错误
   - 建议整改时间：约30分钟

8. ⏳ **hwts/direct_hwts_engine.cc** - 待整改（高优先级）
   - 预估整改位置：16处
   - 建议整改时间：约20分钟

9. ⏳ **hwts/shm_cq.cc** - 待整改（中优先级）
   - 预估整改位置：10处
   - 建议整改时间：约15分钟

10. ⏳ **hwts/async_hwts_engine.cc** - 待整改（中优先级）
    - 预估整改位置：8处
    - 建议整改时间：约10分钟

11. ⏳ **hwts/package_rebuilder.cc** - 待整改（低优先级）
    - 预估整改位置：5处
    - 建议整改时间：约8分钟

---

## 整改统计

| 状态 | 文件数 | 整改位置数 |
|------|--------|-----------|
| 已完成 | 6 | 26 |
| 待整改 | 5 | 68 |
| **总计** | **11** | **94** |

---

## 整改进度

- ✅ 文件完成度：**55%（6/11）**
- ✅ 位置完成度：**28%（26/94）**

---

## 下一步计划

### 优先整改顺序：

1. **stars/stars_engine.cc**（29处）- 最高优先级
2. **hwts/direct_hwts_engine.cc**（16处）- 高优先级
3. **hwts/shm_cq.cc**（10处）- 中优先级
4. **hwts/async_hwts_engine.cc**（8处）- 中优先级
5. **hwts/package_rebuilder.cc**（5处）- 低优先级

### 整改执行建议：

对于每个文件，按以下步骤执行：
1. 搜索所有错误上报宏
2. 分析错误类型（用户错误 vs 内部错误）
3. 添加整改注释和统一搜索标记
4. 检查消息语法
5. 验证整改完整性

---

**当前进度：6/11文件完成（55%）**