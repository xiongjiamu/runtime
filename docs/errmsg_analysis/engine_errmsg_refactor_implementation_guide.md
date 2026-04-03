# Engine目录ERRMsg整改实施指南

## 整改概述

基于业务场景分析和SKILLS_ERRMSG_REFACTOR.md文档，对engine目录进行ERRMsg整改。

## 错误分类结果

### 用户错误（2个场景）
1. **RT_ERROR_INVALID_VALUE**: streamId >= RT_MAX_STREAM_ID
   - **业务场景**: 用户传入的streamId超出有效范围
   - **EE错误码**: EE1000
   - **整改方式**: 使用COND_RETURN_AND_MSG_OUTER_WITH_PARAM

### 内部错误（55个场景）
1. **线程管理错误**: RT_ERROR_ENGINE_THREAD
2. **内存分配错误**: RT_ERROR_MEMORY_ALLOCATION
3. **驱动层错误**: RT_ERROR_DRV_ERR, RT_ERROR_DRV_NULL, RT_ERROR_DRV_MALLOC_FAIL, RT_ERROR_DRV_PTRNULL
4. **任务管理错误**: 任务查询、发送、回收等
5. **SQ操作错误**: SQ查询、操作错误
6. **流管理错误**: 流查询、状态错误
7. **包重建错误**: 包处理错误
8. **共享内存错误**: 内存分配、查询错误

## 整改步骤

### 步骤1：用户错误整改（2个错误上报点）

#### 1.1 shm_cq.cc中的用户错误整改

**错误场景**: streamId >= RT_MAX_STREAM_ID
**位置**: shm_cq.cc中的多个位置

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
    "Query cq shm failed, stream id is too large, stream_id=%u", streamId);
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER_WITH_PARAM((streamId >= RT_MAX_STREAM_ID), RT_ERROR_INVALID_VALUE,
    streamId, "not exceed RT_MAX_STREAM_ID");
```

**需要整改的位置**:
- shm_cq.cc: 第3个streamId >= RT_MAX_STREAM_ID检查

### 步骤2：内部错误整改（55个错误上报点）

#### 2.1 stars_engine.cc整改（14个错误上报点）

**错误场景列表**:
1. RT_ERROR_ENGINE_THREAD: StarsEngine had been started
2. RT_ERROR_MEMORY_ALLOCATION: stars create monitor thread failed
3. RT_ERROR_MEMORY_ALLOCATION: stars create report ras thread failed
4. Get task id by postion failed
5. Query sq head failed
6. Query stream failed (3个位置）
7. Device lost heartbeat
8. Try recycle task failed
9. RT_ERROR_DRV_ERR: Can't find device driver
10. Query sq head failed (重复)
11. stop scheduling in abort failure mode
12. Failed to get sq enable
13. Stream is in abort status
14. get sq head/tail/enable/set sq head failed (4个SQ操作错误）

**整改方式**: 统一使用EE9999

#### 2.2 hwts_engine.cc整改（11个错误上报点）

**错误场景列表**:
1. task factory is nullptr
2. shmCq_ Init failed
3. create recycle thread failed
4. new shmInfo memory fail
5. Get manage fail
6. Alloc logic cq failed
7. Query stream failed
8. Query Task status failed
9. SendTask fail
10. aicpu model retCode
11. can't find task from factory
12. Get null task from report

**整改方式**: 统一使用EE9999

#### 2.3 direct_hwts_engine.cc整改（12个错误上报点）

**错误场景列表**:
1. RT_ERROR_DRV_NULL: Not found drv info
2. RT_ERROR_ENGINE_THREAD: DirectHwtsEngine already start
3. RT_ERROR_MEMORY_ALLOCATION: create recycle thread failed
4. shmCq_ Init failed
5. new shmInfo memory fail
6. Get manage fail
7. Alloc logic cq failed
8. Query stream failed
9. Query Task status failed
10. SendTask fail
11. aicpu model retCode
12. can't find task from factory
13. Get null task from report

**整改方式**: 统一使用EE9999

#### 2.4 async_hwts_engine.cc整改（9个错误上报点）

**错误场景列表**:
1. RT_ERROR_MEMORY_ALLOCATION: Init engine failed, new FifoScheduler failed
2. RT_ERROR_ENGINE_THREAD: Engine start failed, notifier_ can not be nullptr
3. RT_ERROR_MEMORY_ALLOCATION: Engine start failed, notifier_ can not be nullptr (4个位置）
4. monitor/send/receive thread start failed (3个位置）
5. Push task failed

**整改方式**: 统一使用EE9999

#### 2.5 package_rebuilder.cc整改（5个错误上报点）

**错误场景列表**:
1. Report missing SOP/EOP flag
2. Report invalid MOP flag
3. Report rebuilder memory alloc fail
4. Report rebuilder memory set zero fail
5. Report rebuilder memory not found

**整改方式**: 统一使用EE9999

#### 2.6 shm_cq.cc整改（8个错误上报点）

**错误场景列表**:
1. Failed to allocate virtual cq
2. Failed to allocate virtual cq (重复)
3. RT_ERROR_DRV_MALLOC_FAIL: Malloc failed
4. RT_ERROR_DRV_PTRNULL: Query cq shm failed, virtual SQ address is NULL (3个位置）
5. RT_ERROR_INVALID_VALUE: Query cq shm failed, stream id is too large (4个位置)

**整改方式**: 统一使用EE9999，用户错误使用EE1000

## 整改模板

### 用户错误整改模板

```cpp
// 整改前
COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
    "Query cq shm failed, stream id is too large, stream_id=%u", streamId);

// 整改后
COND_RETURN_AND_MSG_OUTER_WITH_PARAM((streamId >= RT_MAX_STREAM_ID), RT_ERROR_INVALID_VALUE,
    streamId, "not exceed RT_MAX_STREAM_ID");
```

### 内部错误整改模板

```cpp
// 整改前
COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD,
    "StarsEngine had been started.");

// 整改后
COND_RETURN_AND_MSG_OUTER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD,
    ErrorCode::EE9999, "StarsEngine had been started.");
```

## 整改检查清单

### 用户错误整改
- [ ] shm_cq.cc中的4个streamId >= RT_MAX_STREAM_ID检查都整改完成
- [ ] 使用COND_RETURN_AND_MSG_OUTER_WITH_PARAM宏
- [ ] 错误码使用EE1000
- [ ] 错误消息优化为用户友好描述

### 内部错误整改
- [ ] stars_engine.cc中的14个错误上报点整改完成
- [ ] hwts_engine.cc中的11个错误上报点整改完成
- [ ] direct_hwts_engine.cc中的12个错误上报点整改完成
- [ ] async_hwts_engine.cc中的9个错误错误上报点整改完成
- [ ] package_rebuilder.cc中的5个错误上报点整改完成
- [ ] shm_cq.cc中的8个错误上报点整改完成
- [ ] 所有内部错误都使用EE9999
- [ ] 所有错误消息都优化为技术性描述

### 代码质量
- [ ] 所有文件都添加了engine_error_code_mapping.h引用
- [ ] 宏使用符合SKILLS_ERRMSG_REFACTOR.md规范
- [ ] 没有使用已废弃的宏
- [ ] 编译通过
- [ ] 单元测试通过

## 整改效果预期

1. **错误码统一**: 
   - 用户错误统一使用EE1000
   - 内部错误统一使用EE9999
   - 错误码分类清晰明确

2. **错误消息优化**:
   - 用户错误消息能够指导用户自闭环
   - 内部错误消息包含足够的技术细节
   - 消息格式统一规范

3. **业务场景明确**:
   - 每个错误都有明确的业务场景分析
   - 错误原因和解决方案清晰
   - 便于问题排查和定位

## 风险和缓解措施

### 风险1：编译错误
**缓解措施**: 
- 逐步整改，每整改一个文件就编译测试
- 使用备份文件，确保可以回滚

### 风险2：功能回归
**缓解措施**:
- 保留原有的错误码映射关系
- 确保错误信息不丢失
- 进行充分的功能测试

### 风险3：性能影响
**缓解措施**:
- 错误码映射函数使用switch，性能影响小
- 错误消息格式化保持原有逻辑
- 进行性能测试对比

## 实施建议

### 建议1：分阶段实施
1. **第一阶段**: 整改用户错误（2个错误上报点）
2. **第二阶段**: 整改内部错误（55个错误上报点）
3. **第三阶段**: 测试验证
4. **第四阶段**: 文档更新

### 建议2：使用自动化工具
1. 使用提供的PowerShell或Python脚本
2. 逐步替换，便于review和回滚
3. 自动化编译测试

### 建议3：充分测试
1. 单元测试覆盖所有错误场景
2. 集成测试验证错误信息传递
3. 性能测试确保无性能退化

---

**文档版本**: v1.0
**创建时间**: 2026-04-02
**基于文档**: SKILLS_ERRMSG_REFACTOR.md, engine_errmsg_analysis.md, engine_business_scenario_analysis.md