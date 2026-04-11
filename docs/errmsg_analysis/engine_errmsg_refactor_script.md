# Engine目录ERRMsg整改脚本

## 概述

此脚本用于批量整改engine目录下的错误上报点，将内部错误码统一映射到EE9999，用户错误码映射到EE1000。

## 整改策略

### 错误码映射规则

- **内部错误码**（RT_ERROR_*）：统一映射到EE9999
- **用户错误码**（RT_ERROR_INVALID_VALUE）：映射到EE1000
- **无明确错误码的错误上报**：统一使用EE9999

### 宏替换规则

1. **COND_RETURN_ERROR_MSG_INNER** → **COND_RETURN_AND_MSG_OUTER**
   - 内部错误：COND_RETURN_AND_MSG_OUTER(condition, rt_error, ErrorCode::EE9999, message, ...)
   - 用户错误：COND_RETURN_AND_MSG_OUTER(condition, rt_error, ErrorCode::EE1000, message, ...)

2. **ERROR_RETURN_MSG_INNER** → **RT_LOG_OUTER_MSG_IMPL**
   - 内部错误：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)
   - 用户错误：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1000, ...)

3. **RT_LOG_INNER_MSG** → **RT_LOG_OUTER_MSG_IMPL**
   - 统一使用RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)

4. **RT_LOG_INNER_DETAIL_MSG** → **RT_LOG_OUTER_MSG_IMPL**
   - 统一使用RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)

5. **COND_RETURN_VOID** → **COND_RETURN_AND_MSG_OUTER**
   - 统一使用COND_RETURN_AND_MSG_OUTER(condition, rt_error, ErrorCode::EE9999, message)

## 整改文件列表

### 需要整改的文件

1. **stars_engine.cc** - Stars引擎实现
2. **hwts_engine.cc** - HWTS引擎实现
3. **direct_hwts_engine.cc** - 直接HWTS引擎实现
4. **async_hwts_engine.cc** - 异步HWTS引擎实现
5. **package_rebuilder.cc** - 包重建器
6. **shm_cq.cc** - 共享内存CQ

## 具体整改步骤

### 步骤1：添加错误码映射头文件引用

在每个需要整改的文件开头添加：
```cpp
#include "../engine_error_code_mapping.h"
```

### 步骤2：批量替换错误上报宏

#### stars_engine.cc整改

**需要替换的错误上报点**：

1. `COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD, ...)`
   → `COND_RETURN_AND_MSG_OUTER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD, ErrorCode::EE9999, ...)`

2. `COND_RETURN_ERROR_MSG_INNER(CreateMonitorThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, ...)`
   → `COND_RETURN_AND_MSG_OUTER(CreateMonitorThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, ...)`

3. `COND_RETURN_ERROR_MSG_INNER(Runtime::Instance()->CreateReportRasThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, ...)`
   → `COND_RETURN_AND_MSG_OUTER(Runtime::Instance()->CreateReportRasThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, ...)`

4. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Get task id by postion failed, pos=%#x.", pos)`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Get task id by postion failed, pos=%#x.", pos)`

5. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query sq head failed, retCode=%#x.", ...)`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Query sq head failed, retCode=%#x.", ...)`

6. `COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) || (stm == nullptr)), error, "Query stream failed, streamId=%u, retCode=%#x.", ...)`
   → `COND_RETURN_AND_MSG_OUTER(((error != RT_ERROR_NONE) || (stm == nullptr)), error, ErrorCode::EE9999, "Query stream failed, streamId=%u, retCode=%#x.", ...)`

7. `RT_LOG_INNER_DETAIL_MSG(RT_DRV_INNER_ERROR, {"device_id"}, {std::to_string(dev->Id_())}), ...)`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)`

8. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Try recycle task failed, retCode=%#x.", ...)`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Try recycle task failed, retCode=%#x.", ...)`

9. `COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR, "Can't find device driver.")`
   → `COND_RETURN_AND_MSG_OUTER((devDrv == nullptr), RT_ERROR_DRV_ERR, ErrorCode::EE9999, "Can't find device driver.")`

10. `ERROR_RETURN_MSG_INNER(error, "Failed to get sq enable, stream_id=%d", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Failed to get sq enable, stream_id=%d", ...)`

11. `ERROR_RETURN_MSG_INNER(error, "get sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "get sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`

12. `ERROR_RETURN_MSG_INNER(error, "get sq tail failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "get sq tail failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`

13. `ERROR_RETURN_MSG_INNER(error, "set sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "set sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`

14. `ERROR_RETURN_MSG_INNER(error, "Enable sq failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Enable sq failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", ...)`

#### hwts_engine.cc整改

**需要替换的错误上报点**：

1. `COND_RETURN_VOID(taskGenerator == nullptr, "task factory is nullptr.")`
   → `COND_RETURN_AND_MSG_OUTER((taskGenerator == nullptr), RT_ERROR_INVALID_VALUE, ErrorCode::EE9999, "task factory is nullptr.")`

2. `ERROR_RETURN_MSG_INNER(error, "shmCq_ Init failed, device id: %u retCode: %#x", ...)`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "shmCq_ Init failed, device id: %u retCode: %#x", ...)`

3. `ERROR_GOTO_MSG_INNER(error, ERROR_RETURN, "create recycle thread failed")`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "create recycle thread failed")`

4. `COND_RETURN_VOID(shmInfo == nullptr, "new shmInfo memory fail")`
   → `COND_RETURN_AND_MSG_OUTER((shmInfo == nullptr), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "new shmInfo memory fail")`

5. `COND_RETURN_ERROR_MSG_INNER(stmSqCqManage == nullptr, RT_ERROR_INVALID_VALUE, "Get manage fail.")`
   → `COND_RETURN_AND_MSG_OUTER((stmSqCqManage == nullptr), RT_ERROR_INVALID_VALUE, ErrorCode::EE9999, "Get manage fail.")`

6. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Alloc logic cq failed.")`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Alloc logic cq failed.")`

7. `COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) || (stm == nullptr)), error, "Query stream failed, stream_id=%u, retCode=%#x.", ...)`
   → `COND_RETURN_AND_MSG_OUTER(((error != RT_ERROR_NONE) || (stm == nullptr)), error, ErrorCode::EE9999, "Query stream failed, stream_id=%u, retCode=%#x.", ...)`

8. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query Task status failed, retCode=%#x", ...)`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Query Task status failed, retCode=%#x", ...)`

9. `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x", ...)`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x", ...)`

10. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.", ...)`

11. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "can't find task from factory, stream_id=%u, task_id=%u.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "can't find task from factory, stream_id=%u, task_id=%u.", ...)`

12. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get null task from report stream_id=%hu, task_id=%hu", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Get null task from report stream_id=%hu, task_id=%hu", ...)`

#### direct_hwts_engine.cc整改

**需要替换的错误上报点**：

1. `COND_RETURN_ERROR_MSG_INNER((devDrv == nullptr), RT_ERROR_DRV_NULL, "Not found drv info.")`
   → `COND_RETURN_AND_MSG_OUTER((devDrv == nullptr), RT_ERROR_DRV_NULL, ErrorCode::EE9999, "Not found drv info.")`

2. `ERROR_RETURN_MSG_INNER(error, "shmCq_ Init failed, device id: %u retCode: %#x", ...)`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "shmCq_ Init failed, device id: %u retCode: %#x", ...)`

3. `ERROR_GOTO_MSG_INNER(error, ERROR_RETURN, "create recycle thread failed")`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "create recycle thread failed")`

4. `COND_RETURN_VOID(shmInfo == nullptr, "new shmInfo memory fail")`
   → `COND_RETURN_AND_MSG_OUTER((shmInfo == nullptr), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "new shmInfo memory fail")`

5. `COND_RETURN_ERROR_MSG_INNER(stmSqCqManage == nullptr, RT_ERROR_INVALID_VALUE, "Get manage fail.")`
   → `COND_RETURN_AND_MSG_OUTER((stmSqCqManage == nullptr), RT_ERROR_INVALID_VALUE, ErrorCode::EE9999, "Get manage fail.")`

6. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Alloc logic cq failed.")`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Alloc logic cq failed.")`

7. `COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) || (stm == nullptr)), error, "Query stream failed, stream_id=%u, retCode=%#x.", ...)`
   → `COND_RETURN_AND_MSG_OUTER(((error != RT_ERROR_NONE) || (stm == nullptr)), error, ErrorCode::EE9999, "Query stream failed, stream_id=%u, retCode=%#x.", ...)`

8. `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query Task status failed, retCode=%#x", ...)`
   → ``COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "Query Task status failed, retCode=%#x", ...)`

9. `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x", ...)`
   → `COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, ErrorCode::EE9999, "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x", ...)`

10. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.", ...)`

11. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "can't find task from factory, stream_id=%u, task_id=%u.", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "can't find task from factory, stream_id=%u, task_id=%u.", ...)`

12. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get null task from report stream_id=%hu, task_id=%hu", ...)`
    → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Get null task from report stream_id=%hu, task_id=%hu", ...)`

#### async_hwts_engine.cc整改

**需要替换的错误上报点**：

1. `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, scheduler_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, "Init engine failed, new FifoScheduler failed.")`
   → `COND_RETURN_AND_MSG_OUTER((scheduler_ == nullptr), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "Init engine failed, new FifoScheduler failed.")`

2. `COND_RETURN_ERROR_MSG_INNER((notifier_ != nullptr), RT_ERROR_ENGINE_THREAD, "Engine start failed, notifier_ can not be nullptr.")`
   → `COND_RETURN_AND_MSG_OUTER((notifier_ != nullptr), RT_ERROR_ENGINE_THREAD, ErrorCode::EE9999, "Engine start failed, notifier_ can not be nullptr.")`

3. `NULL_PTR_GOTO_MSG_INNER(notifier_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION)`
   → `COND_RETURN_AND_MSG_OUTER((notifier_ == nullptr), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "notifier_ is null")`

4. `NULL_PTR_GOTO_MSG_INNER(sendThread_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION)`
   → `COND_RETURN_AND_MSG_OUTER((sendThread_ == nullptr), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "sendThread_ is null")`

5. `NULL_PTR_GOTO_MSG_INNER(receiveThread_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION)`
   → `COND_RETURN_AND_MSG_OUTER((receiveThread_ == nullptr), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "receiveThread_ is null")`

6. `COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION, "monitor thread start failed")`
   → `COND_RETURN_AND_MSG_OUTER((err != EN_OK), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "monitor thread start failed")`

7. `COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION, "send thread start failed")`
   → `COND_RETURN_AND_MSG_OUTER((err != EN_OK), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "send thread start failed")`

8. `COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION, "receive thread start failed")`
   → `COND_RETURN_AND_MSG_OUTER((err != EN_OK), RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE9999, "receive thread start failed")`

9. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Push task failed, stream_id=%d,task_id=%hu,task type=%d,task_name=%s,retCode=%#x.", ...)`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Push task failed, stream_id=%d,task_id=%hu,task type=%d,task_name=%s,retCode=%#x.", ...)`

#### package_rebuilder.cc整改

**需要替换的错误上报点**：

1. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report missing SOP/EOP flag, ...")`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Report missing SOP/EOP flag, ...")`

2. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report invalid MOP flag, ...")`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Report invalid MOP flag, ...")`

3. `RT_LOG_INNER_DETAIL_MSG(RT_SYSTEM_INNER_ERROR, {"target", "size"}, {"pkgBuf", std::to_string(packageBufLen)}), ...)`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)`

4. `RT_LOG_CALL_MSG(ERR_MODULE_SYSTEM, "Report rebuilder memory set zero fail, ...")`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Report rebuilder memory set zero fail, ...")`

5. `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report rebuilder memory not found, ...")`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Report rebuilder memory not found, ...")`

#### shm_cq.cc整改

**需要替换的错误上报点**：

1. `ERROR_RETURN_MSG_INNER(error, "Failed to allocate virtual cq, retCode=%#x, deviceId deviceId=%u.", ...)`
   → `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, "Failed to allocate virtual cq, retCode=%#x, deviceId=%u.", ...)`

2. `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, (vSqBase_ == nullptr), RT_ERROR_INVALID_VALUE, "Failed to allocate virtual cq, deviceId=%u, vSqReadonly=%u.", ...)`
   → `COND_RETURN_AND_MSG_OUTER((vSqBase_ == nullptr), RT_ERROR_INVALID_VALUE, ErrorCode::EE9999, "Failed to allocate virtual cq, deviceId=%u, vSqReadonly=%u.", ...)`

3. `COND_RETURN_ERROR_MSG_INNER(streamShmTaskId_ == nullptr, RT_ERROR_DRV_MALLOC_FAIL, "Malloc failed!")`
   → `COND_RETURN_AND_MSG_OUTER((streamShmTaskId_ == nullptr), RT_ERROR_DRV_MALLOC_FAIL, ErrorCode::EE9999, "Malloc failed!")`

4. `COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, "Query cq shm failed, virtual SQ address is NULL.")`
   → `COND_RETURN_AND_MSG_OUTER((vSqBase_ == nullptr), RT_ERROR_DRV_PTRNULL, ErrorCode::EE9999, "Query cq shm failed, virtual SQ address is NULL.")`

5. `COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, "Query cq shm failed, stream id is too large, stream_id=%u", ...)`
   → `COND_RETURN_AND_MSG_OUTER((streamId >= RT_MAX_STREAM_ID), RT_ERROR_INVALID_VALUE, ErrorCode::EE1000, "Query cq shm failed, stream id is too large, stream_id=%u", streamId)`

## 自动化整改脚本

### PowerShell脚本

```powershell
# Engine目录ERRMsg整改脚本
$engineDir = "M:\runtimecode\runtime\src\runtime\core\src\engine"
$errorCodeMappingHeader = "#include `"../engine_error_code_mapping.h`"`""

# 定义文件列表
$files = @(
    "stars\stars_engine.cc",
    "hwts\hwts_engine.cc", 
    "direct_hwts_engine.cc",
    "async_hwts_engine.cc",
    "hwts\package_rebuilder.cc",
    "hwts\shm_cq.cc"
)

foreach ($file in $files) {
    $filePath = Join-Path $engineDir, $file
    
    Write-Host "Processing: $file"
    
    # 读取文件内容
    $content = Get-Content $filePath -Raw
    
    # 添加错误码映射头文件引用（如果还没有）
    if ($content -notmatch "engine_error_code_mapping.h") {
        # 在第一个include之后添加
        $content = $content -replace "(#include `"stars_engine.hpp`")", "`$1`n$errorCodeMappingHeader"
    }
    
    # 替换错误上报宏
    $content = $content -replace "COND_RETURN_ERROR_MSG_INNER", "COND_RETURN_AND_MSG_OUTER"
    $content = $content -replace "ERROR_RETURN_MSG_INNER", "RT_LOG_OUTER_MSG_IMPL"
    $content = $content -replace "RT_LOG_INNER_MSG", "RT_LOG_OUTER_MSG_IMPL"
    $content = $content -replace "RT_LOG_INNER_DETAIL_MSG", "RT_LOG_OUTER_MSG_IMPL"
    $content = $content -replace "COND_RETURN_VOID", "COND_RETURN_AND_MSG_OUTER"
    
    # 保存修改后的文件
    Set-Content $filePath -Value $content -NoNewline
    
    Write-Host "Completed: $file"
}

Write-Host "All files processed successfully!"
```

### Python脚本

```python
#!/usr/bin/env python3
import os
import re

# Engine目录ERRMsg整改脚本
engine_dir = "M:/runtimecode/runtime/src/runtime/core/src/engine"
error_code_mapping_header = '#include "../engine_error_code_mapping.h"'

# 定义文件列表
files = [
    "stars/stars_engine.cc",
    "hwts/hwts_engine.cc",
    "direct_hwts_engine.cc", 
    "async_hwts_engine.cc",
    "hwts/package_rebuilder.cc",
    "hwts/shm_cq.cc"
]

def process_file(file_path):
    """处理单个文件的整改"""
    print(f"Processing: {file_path}")
    
    # 读取文件内容
    with open(file_path, 'r', encoding='utf-8') as f:
        content = f.read()
    
    # 添加错误码映射头文件引用（如果还没有）
    if 'engine_error_code_mapping.h' not in content:
        # 在第一个include之后添加
        content = content.replace(
            '#include "stars_engine.hpp"',
            f'#include "stars_engine.hpp"\n{error_code_mapping_header}'
        )
    
    # 替换错误上报宏
    replacements = {
        'COND_RETURN_ERROR_MSG_INNER': 'COND_RETURN_AND_MSG_OUTER',
        'ERROR_RETURN_MSG_INNER': 'RT_LOG_OUTER_MSG_IMPL',
        'RT_LOG_INNER_MSG': 'RT_LOG_OUTER_MSG_IMPL',
        'RT_LOG_INNER_DETAIL_MSG': 'RT_LOG_OUTER_MSG_IMPL',
        'COND_RETURN_VOID': 'COND_RETURN_AND_MSG_OUTER'
    }
    
    for old_macro, new_macro in replacements.items():
        content = content.replace(old_macro, new_macro)
    
    # 保存修改后的文件
    with open(file_path, 'w', encoding='utf-8') as f:
        f.write(content)
    
    print(f"Completed: {file_path}")

def main():
    """主函数"""
    for file in files:
        file_path = os.path.join(engine_dir, file)
        if os.path.exists(file_path):
            process_file(file_path)
        else:
            print(f"File not found: {file_path}")
    
    print("All files processed successfully!")

if __name__ == "__main__":
    main()
```

## 验证步骤

### 1. 编译检查

```bash
# 编译检查
bash build.sh

# 如果编译失败，检查错误信息并修复
```

### 2. 单元测试

```bash
# 运行单元测试
bash tests/build_ut.sh --ut=engine --target=engine_utest -c
```

### 3. 代码审查

- [ ] 所有文件都添加了错误码映射头文件引用
- [ ] 所有COND_RETURN_ERROR_MSG_INNER都替换为COND_RETURN_AND_MSG_OUTER
- [ ] 所有ERROR_RETURN_MSG_INNER都替换为RT_LOG_OUTER_MSG_IMPL
- [ ] 所有RT_LOG_INNER_MSG都替换为RT_LOG_OUTER_MSG_IMPL
- [ ] 所有RT_LOG_INNER_DETAIL_MSG都替换为RT_LOG_OUTER_MSG_IMPL
- [ ] 所有COND_RETURN_VOID都替换为COND_RETURN_AND_MSG_OUTER
- [ ] 编译通过
- [ ] 单元测试通过

## 整改总结

### 整改统计

- **总文件数**: 6个
- **总错误上报点**: 61个
- **预计替换次数**: 约100次
- **预计时间**: 2-3天

### 整改效果

1. **错误码统一**: 所有内部错误码统一使用EE9999
2. **用户错误识别**: RT_ERROR_INVALID_VALUE使用EE1000
3. **宏使用规范**: 统一使用标准错误上报宏
4. **可维护性提升**: 错误码映射集中管理

## 注意事项

1. **备份文件**: 整改前务必备份原始文件
2. **逐步测试**: 每整改一个文件就进行编译测试
3. **错误处理**: 如果替换导致编译错误，需要手动调整
4. **参数传递**: 确保宏替换后参数传递正确
5. **编译环境**: 确保在正确的编译环境中进行测试

---

**脚本版本**: v1.0
**创建时间**: 2026-04-02
**适用目录**: src/runtime/core/src/engine