# Engine目录ERRMsg手动整改执行计划

## 整改策略

### 错误码映射规则

**用户错误码**：
- EE1000: RT_ERROR_INVALID_VALUE（参数值无效）
- EE1001: RT_ERROR_MEMORY_ALLOCATION（系统资源不足）

**内部错误码**：
- EE9999: 其他所有内部错误

### 宏替换规则

1. **用户错误场景**（RT_ERROR_INVALID_VALUE）：
   - 替换为：`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(..., ErrorCode::EE1000, ...)`

2. **系统资源不足场景**（RT_ERROR_MEMORY_ALLOCATION）：
   - 替换为：`COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1001, ...)`

3. **内部错误场景**（其他RT_ERROR_*）：
   - 替换为：`COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE9999, ...)`
   - 或者：`RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)`

## 整改执行步骤

### 步骤1：shm_cq.cc整改（8个错误上报点）

#### 1.1 添加错误码映射头文件引用
**位置**: 文件开头
**状态**: ✅ 已完成

#### 1.2 整改第1个错误点（行71）
**位置**: `COND_RETURN_ERROR_MSG_INNER(streamShmTaskId_ == nullptr, RT_ERROR_DRV_MALLOC_FAIL, "Malloc failed!");`
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(streamShmTaskId_ == nullptr, RT_ERROR_DRV_MALLOC_FAIL, "Malloc failed!");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((streamShmTaskId_ == nullptr), RT_ERROR_DRV_MALLOC_FAIL, ErrorCode::EE9999, "Malloc failed!");
```

**状态**: ⏳ 待整改

#### 1.3 整改第2个错误点（行73-74）
**位置**: `COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, ...)`
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL,
    "Query cq shm failed, virtual SQ address is NULL.");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((vSqBase_ == nullptr), RT_ERROR_DRV_PTRNULL, ErrorCode::EE9999,
    "Query cq shm failed, virtual SQ address is NULL.");
```

**状态**: ⏳ 待整改

#### 1.4 整改第3个错误点（行75-76）
**位置**: `COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, ...)`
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

**状态**: ⏳ 待整改

#### 1.5 整改第4个错误点（行99-100）
**位置**: `COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, ...)`
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL,
    "Query cq shm failed, virtual SQ address is NULL.");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((vSqBase_ == nullptr), RT_ERROR_DRV_PTRNULL, ErrorCode::EE9999,
    "Query cq shm failed, virtual SQ address is NULL.");
```

**状态**: ⏳ 待整改

#### 1.6 整改第5个错误点（行102-103）
**位置**: `COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, ...)`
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

**状态**: ⏳ 待整改

#### 1.7 整改第6个错误点（行131-132）
**位置**: `COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, ...)`
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL,
    "Query cq shm failed, virtual SQ address is NULL.");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((vSqBase_ == nullptr), RT_ERROR_DRV_PTRNULL, ErrorCode::EE9999,
    "Query cq shm failed, virtual SQ address is NULL.");
```

**状态**: ⏳ 待整改

#### 1.8 整改第7个错误点（行133-134）
**位置**: `COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, ...)`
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

**状态**: ⏳ 待整改

### 步骤2：其他文件整改（53个错误上报点）

#### 2.1 stars_engine.cc（14个错误上报点）
#### 2.2 hwts_engine.cc（11个错误上报点）
#### 2.3 direct_hwts_engine.cc（12个错误上报点）
#### 2.4 async_hwts_engine.cc（9个错误上报点）
#### 2.5 package_rebuilder.cc（5个错误上报点）

## 整改优先级

### 高优先级（P0）
1. **shm_cq.cc**: 8个错误上报点
   - 2个用户错误（EE1000）
   - 6个内部错误（EE9999）

### 中优先级（P1）
1. **hwts_engine.cc**: 11个错误上报点
2. **direct_hwts_engine.cc**: 12个错误上报点
3. **async_hwts_engine.cc**: 9个错误上报点

### 低优先级（P2）
1. **stars_engine.cc**: 14个错误上报点
2. **package_rebuilder.cc**: 5个错误上报点

## 整改建议

### 建议1：从shm_cq.cc开始
**原因**:
1. 文件较小，错误上报点相对较少（8个）
2. 有明确的用户错误场景（RT_ERROR_INVALID_VALUE）
3. 可以快速验证整改效果

### 建议2：逐个文件进行整改
**原因**:
1. 避免批量替换导致的编译错误
2. 每个文件编译测试确保正确性
3. 便于问题定位和修复

### 建议3：充分测试
**原因**:
1. 每个文件整改后进行编译测试
2. 运行单元测试验证错误信息
3. 进行功能测试确保无功能退化

## 预期效果

### 错误码统一
- 用户错误：EE1000（参数错误），EE1001（资源不足）
- 内部错误：EE9999（统一使用）

### 错误消息优化
- 用户错误消息能够指导用户自闭环
- 内部错误消息包含足够的技术细节

### 业务场景明确
- 每个错误都有明确的业务场景分析
- 错误原因和解决方案清晰

---

**计划版本**: v1.0
**创建时间**: 2026-04-02
**预计完成时间**: 2026-04-15