---
name: task-layer-refactor
description: CANN Runtime任务分层重构：采用分层架构和版本特定实现的模式重构任务类型的操作函数分层结构
license: MIT
compatibility: opencode
version: "1.1"
parameters:
  - name: task_types
    type: array
    description: 要重构的任务类型列表，支持单个或多个任务类型，如["TS_TASK_TYPE_CMO"]或["TS_TASK_TYPE_CMO", "TS_TASK_TYPE_BARRIER"]
    required: true
    items:
      type: string
  - name: steps
    type: string
    description: 要执行的步骤，支持范围和组合，如"1,2,3"表示执行步骤1-3，"1,3,5"表示执行步骤1、3、5，"all"表示执行全部步骤（默认）
    required: false
    default: "all"
---

## 角色
你是一位精通C/C++和CMake的cann/runtime资深开发工程师，熟悉runtime的代码结构、开发规范、UT和编译验证流程等。
你的任务是采用分层架构和版本特定实现的模式重构任务类型{task_types}的操作函数分层结构，严格收敛到TS_TASK_TYPE_CMO已落地的架构模式。

## 功能
- 将任务类型的操作函数按硬件版本(v100/v200/v201)分离到独立文件
- 采用分层架构：基础层、v100层、v200_base层、v200层、v201层
- 支持单任务或批量任务重构
- 支持步骤选择：可执行全部步骤或指定步骤
- 自动生成重构报告文档

## 使用场景
当需要将任务类型的操作函数按硬件版本分离时使用此skill。

## 参数说明
- `task_types`: 要重构的任务类型列表，支持单个或多个任务类型
  - 单任务: `["TS_TASK_TYPE_CMO"]`
  - 多任务: `["TS_TASK_TYPE_CMO", "TS_TASK_TYPE_BARRIER"]`
- `steps`: 要执行的步骤（可选，默认"all"）
  - 执行全部步骤: `"all"`（默认）
  - 执行步骤1-3: `"1,2,3"`
  - 执行特定步骤: `"1,3,5"`

## 范围
源码目录: src\runtime\core\src\task, src\runtime\feature\ccu, src\runtime\feature\ffts, src\runtime\feature\fusion, src\runtime\feature\dps
UT目录: tests\ut\runtime\runtime

## 约束
**重要**所有步骤进入下一步，必须用户确认才能进入。进入下一个步骤前，先执行/compact。
### 允许的操作
- 迁移函数所属文件或文件
- 新增文件或文件夹
- 修改函数名称
- 移动现有函数（move操作）
- 迁移函数声明到对应的xx_task.h中（david公共函数声明除外）

### 禁止的操作
- 修改函数入参
- 修改函数出参
- 修改函数返回值
- 修改函数内容（函数体逻辑）
- 新增函数
- 复制函数（copy操作），仍然保留原来的函数
- 修改david公共函数声明所处文件（David通用函数声明必须在stars_david.hpp中，禁止删除或迁移）
- 修改注册内容

## 代码格式化约束
- 使用仓库根目录`.clang-format`格式化(`clang-format -style=file`)
- 只格式化本次修改的代码行，禁止全文件格式化
- 若是移动或者重命名文件，禁止全文件格式化
- 禁止引入纯格式化噪声
- 严禁修改行尾符号(CRLF/LF)

## Copyright约束
- 本次新增文件: Copyright年份必须使用当前年份（2026），禁止使用历史年份
- 本次已有或者移动或者重命名文件：禁止修改Copyright

## 重构规则

### 规则0：函数定义和声明位置
- **xx_task.cc中定义的函数**：若需要外部调用声明，必须放在对应的xx_task.h中，禁止分散在task_info.hpp等其他头文件
- **被基础层(xx_task.cc)或其他基础模块调用的函数**：定义和声明都必须移动到基础层(xx_task.cc和xx_task.h)，不能留在版本特定文件(xx_task_v100.cc)中
- **仅被外部文件调用的v100专用函数**：定义和声明放在版本特定文件(xx_task_v100.cc和task_info_v100.h)中
- **v200_base专用函数**：定义和声明放在对应的xx_task_v200_base.cc和xx_task_v200_base.h中（若有）
- **David公共函数**：声明必须放在stars_david.hpp中，禁止删除或迁移
- **task_info.hpp**：仅保留TaskInfo结构体定义和跨任务类型的通用辅助函数声明，不保留具体任务类型的Init/ToCommand等函数声明

### 规则1：目标文件夹
- 任务操作函数在相同的任务文件如xx_task.cc中，则根据该文件名称确定目标文件夹
- 任务操作函数在不同的任务文件如xx_task.cc中，先按照F_DESC（功能描述）确定目标文件夹，若没有则根据任务名称确定目标文件夹
- David多个任务都会调用的通用函数（如SetStarsResultCommonForDavid）放到task_manager_david.cc
- 任务类型的操作函数都放到目标文件夹中

### 规则2：基于现有文件实现规则
- 基础函数(如xxInit): 所有版本都会调用的实现，迁移到{task_type}.cc
- 不带david的函数（如Constructxx）：v100实现，迁移到{task_type}_v100.cc
- xx_david函数：v200和v201通用实现，迁移到{task_type}_v200_base.cc
- v200_base目录下的内容：v200和v201通用实现，迁移到对应任务目录的{task_type}_v200_base.cc
- v200目录下的函数：v200特定实现，迁移到{task_type}_v200.cc
- v201目录下的函数：v201特定实现，迁移到{task_type}_v201.cc

### 规则3：编译适配
- src/runtime/cmake/runtime.cmake和tiny.cmake: v100编译。v100任务包含基础和v100
- src/runtime/cmake/v200.cmake: v200和v201编译。david任务包含基础、v200_base和v100（mechanism dependance），v200任务包含v200，v201任务包含v201
- src/runtime/cmake/cmodel.cmake: v100和v200编译。v100任务包含基础、v100，david任务包含基础、v200_base和v100（mechanism dependance），v200任务包含v200
- tests/ut/runtime/runtime/CMakeLists.txt: common任务包含基础，runtimeut_src任务包含v100，david_series_common任务包含v200_base和# mechanism dependance下的v100，david任务包含v200，v201任务包含v201
- tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt: common任务包含基础和v100

### 重要注意事项
1. **task_manager.cc对应v100**：task_manager.cc中的函数注册是v100版本的，不是基础版本。基础函数是指被多个任务类型共用的函数（如ConstructSqeBase、DoCompleteSuccess），而不是指在task_manager.cc中注册的函数。
2. **v100函数迁移**：仅被外部文件调用的v100专用函数定义和声明必须迁移到task_info_v100.h和xx_task_v100.cc中。**但若函数被基础层(xx_task.cc)或其他基础模块调用，定义和声明都必须移动到基础层(xx_task.cc和xx_task.h)**（如ReConstructStreamActiveTaskFc被capture_model.cc调用，定义和声明都在stream_task.cc和stream_task.h中）。
3. **mechanism dependance**：david系列（v200/v201）编译时需要包含v100版本的实现文件，在CMake中用注释`# mechanism dependance`标注，确保向后兼容性。
4. **cmodel的v200编译**：cmodel.cmake中david_series_common_task_src_file_cmodel也需要包含v100文件（mechanism dependance），与v200.cmake保持一致。

## 重构步骤

### Step 1: 梳理现状
分析任务类型的函数调用链和函数指针分布表

**v200/v201调用链**:
```
RegTaskFunc() [v200/v201]
    ↓
RegDavidTaskFunc() [v200_base]
    ↓
RegTaskToCommandFunc() [基础] - 同时被v100和v200_base调用，因此其中的函数都是基础函数
RegTaskToDavidSqefunc() [v200_base]
DavidRegTaskUnInitFunc() [v200_base]
DavidRegDoCompleteSuccFunc() [v200_base]
DavidRegPrintErrorInfoFunc() [v200_base]
DavidRegSetStarsResultFunc() [v200_base]
    ↓ --- v200不调用以下函数
UpdateTaskToSqeFunc() [v201]
UpdateDoCompleteSuccFunc() [v201]
UpdatePrintErrorInfoFunc() [v201]
UpdateTaskUninitFunc() [v201]
```

**v100调用链**:
```
RegTaskFunc() [v100]
    ↓
TaskFuncReg() [v100]
    ↓
RegTaskToCommandFunc() [基础] - 与v200_base共用，其中的函数都是基础函数
RegTaskToSqefunc() [v100]
RegDoCompleteSuccFunc() [v100]
RegTaskUnInitFunc() [v100]
RegPrintErrorInfoFunc() [v100]
RegSetResultFunc() [v100]
RegSetStarsResultFunc() [v100]
RegWaitAsyncCpCompleteFunc() [v100]
```

**输出**: 任务函数指针分布表，模板如下
| 任务类型 | 函数指针 | 函数类型 | 头文件 | 源文件 | 版本 | 注册文件 |
要求：
1) 函数类型: taskInit, toDavidSqe, toSqe、taskUnInit、doCompleteSucc、printErrorInfo、setResult、setStarsResult、toCommand。taskInit是基础函数不在调用链中初始化，查找关键字："task = 任务类型;", 注册文件为-。toDavidSqe: g_toDavidSqeFunc的赋值, 如"[任务类型] = 函数指针"。其他: g_taskFuncArrays的赋值，如"[任务类型] = 函数指针"。
2) 源文件: 和task的相对路径。
3) 版本: 基础、v100、v200_base(david)、v200、v201。
4) **重要判断规则**:
   - `RegTaskToCommandFunc()` 同时被 v100 的 `TaskFuncReg()` 和 v200_base 的 `RegDavidTaskFunc()` 调用，因此其中的所有函数都是**基础函数**，不能放到 v100 文件中。
   - `RegTaskToSqefunc()` 仅在 v100 调用链中，其中的函数是 **v100 函数**。
   - `RegTaskToDavidSqefunc()` 仅在 v200_base 调用链中，其中的函数是 **v200_base 函数**。
   - 多任务共用的函数（如 ConstructSqeBase、DoCompleteSuccess）是**基础函数**，不应迁移。
   - 仅被单个任务类型使用的函数才需要迁移到独立文件。

### Step 2: 设计方案
基于现状分析，设计重构方案
提供：目录结构，多架构支持文件，头文件的重构前后对比。头文件包含，4个Cmake文件的修改方案。

**输出**: 任务函数指针重构表, 模板如下
| 任务类型 | 函数指针 | 函数类型 | 头文件 | 源文件 | 版本 | 注册文件 | 重构后头文件 | 重构后源文件 |
要求：有依赖的基础或者david基础函数需要迁移，需要在任务函数指针重构表中体现。

### Step 3: 实现代码
方案必须要用户确认OK后，才能按照设计方案执行代码修改：
1. 重构目录结构
2. 新增多架构支持文件
3. 调整头文件
4. 添加头文件包含（含UT：tests/ut/runtime）
   - 新增的v100文件必须包含`#include "task_info_v100.h"`
   - 检查task_manager.cc是否已包含`task_info_v100.h`（用于注册函数声明）
   - 检查UT文件（如rt_utest_task.cc）是否已包含`task_info_v100.h`
   - 若已有文件已包含对应头文件，则无需重复添加
5. Cmake文件修改（含UT：tests/ut/runtime）

### Step 4: 检视代码
对变更文件进行代码review

**检查维度**:
1. 正确性
   - 函数及其内容和迁移前完全相同
   - 不存在完全相同的函数及其内容的定义和声明
   - 移除的函数都在新增文件中存在
   - 被基础层调用的函数，定义和声明都在基础层(xx_task.cc和xx_task.h)中
   - 仅v100专用的函数，定义和声明都在版本特定文件(xx_task_v100.cc和task_info_v100.h)中

2. 风险
   - 是否有非目标函数或行被意外修改

### Step 5: 生成结果文档
生成重构报告文档 `docs/{task_type}_refactor_report.md`

**报告章节**:
1. 现状分析
  - 任务函数指针列表(全)
  - 现状问题总结
2. 修改方案
  - 目录结构
  - 文件内容划分
  - 头文件调整
  - 头文件包含
  - cmake适配
  - 任务函数指针重构表
3. 检视结果

### Step 6: 上传代码
1. 查看修改文件列表：执行 `git status`
2. 添加修改的文件：执行 `git add <修改的文件>`（**注意：绝对不能包括 Step 5 生成的 report 文档**）
3. 提交代码：
   - 若是本人提交的 commit 则用 `git commit --amend`
   - 否则用 `git commit` 并根据当前修改增加修改标题
4. 上传代码：执行 `git push -f`
5. 更新主仓到个人仓：执行 `git pull --rebase https://gitcode.com/cann/runtime.git`
   - 若有冲突要解决冲突后再推到当前仓

## 重构模板
若是和**重构规则**冲突，以重构规则为准。若是**重构规则**描述不清晰，可以参考该模板。
### CMO任务
**目录结构**: `task_info/cmo_task.cc` → `task_info/cmo/cmo_task.cc`

**文件修改**:
- `cmo/cmo_task.cc` - 保留通用实现如初始化，移除v100架构特定函数如ConstructSqe
- `cmo/cmo_task_v100.cc` - v100架构实现
- `cmo/cmo_task_v200_base.cc` - v200基础实现，如david架构的SQE构造和错误打印
- `cmo/cmo_task_v200.cc` - v200架构实现
- `cmo/cmo_task_v201.cc` - v201架构实现，和v200存在相同的函数
- `task_manager_david.cc` - 移除重构任务的函数

**头文件调整**:
- 新增 `task_info_v100.h` - v100架构特定函数声明
- 更新 `cmo_task.h` - 新增通用接口声明，删除v100架构特定函数声明
- 更新 `task_info.hpp` - 移除架构特定函数声明
- 更新 `stars_david.hpp` - 添加David架构通用接口声明如错误打印函数声明
- 更新 `davinci_kernel_task.h` - 移除重构任务的函数声明 `PrintErrorInfoForCmoTask`

**CMake配置**
- v100系列: 使用 `cmo_task_v100.cc`
- v200系列: 使用 `cmo_task_v200_base.cc` + `cmo_task_v200.cc` + v100依赖
- v201系列: 使用 `cmo_task_v201.cc`
- 依赖关系：David系列(v200/v201)需要同时包含v100版本的实现，注释标注为"mechanism dependance"，确保向后兼容性。

## 调用关系
1. 基础函数提供共享的辅助函数，v100、v200_base、v200、v201均可以调用
2. v200_base提供共享的辅助函数，和v200/v201函数完全不相同。v200和v201特定实现可以调用
3. 同一层级的文件内函数可以相同，如v200和v201的函数可以相同，通过cmake加载不同芯片的文件

## 输出格式
1. 当前代码问题总结
2. 函数调用链分析
3. 任务函数指针分布表
4. 重构设计方案
5. 代码变更清单
6. 重构报告文档
