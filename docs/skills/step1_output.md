# Step 1 现状分析输出

## 任务函数指针分布表

| 任务类型 | 函数指针 | 函数类型 | 头文件 | 定义源文件 | 版本 | 注册或调用文件 |
|---|---|---|---|---|---|---|
| AICORE/AIVEC/AICPU | taskInit | AicpuTaskInit | task_info.hpp | davinci_kernel_task.cc:121 | 基础 | aicpu_stars.cc, aicpu_starsv2.cc, context.cc |
| AICORE/AIVEC | taskInit | AicTaskInit | task_info.hpp | davinci_kernel_task.cc:138 | 基础 | aix_c.cc, context.cc, kernel_utils.cc |
| AICORE/AIVEC | taskInit | AicTaskInitV2 | task_info.hpp | davinci_kernel_task.cc:180 | v200_base | aix_c.cc |
| AICORE/AIVEC/AICPU | toCommand | ToCommandBodyForAicAivTask | davinci_kernel_task.h | davinci_kernel_task.cc:313 | 基础 | task_manager.cc:889-890 |
| AICPU | toCommand | ToCommandBodyForAicpuTask | davinci_kernel_task.h | davinci_kernel_task.cc:353 | 基础 | task_manager.cc:888 |
| AICORE/AIVEC/AICPU | toDavidSqe | ConstructDavidAicAivSqeForDavinciTask | stars_david.hpp | stars_david.cc:754(static) | v200_base | stars_david.cc:901-902 |
| AICPU | toDavidSqe | ConstructDavidAICpuSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:21, v201/aix_task_to_sqe.cc:21 | v200, v201 | stars_david.cc:900 |
| AICORE/AIVEC | toSqe | ConstructAicAivSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:1013 | v100 | task_manager.cc:969-970 |
| AICPU | toSqe | ConstructAICpuSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:722 | v100 | task_manager.cc:968 |
| AICORE/AIVEC/AICPU | taskUnInit | DavinciTaskUnInit | davinci_kernel_task.h | v100/davinci_task.cc:142, v200_base/davinci_task.cc:46 | v100, v200_base | task_manager.cc:1055-1057, task_manager_david.cc:339-341 |
| AICORE/AIVEC/AICPU | doCompleteSucc | DoCompleteSuccessForDavinciTask | davinci_kernel_task.h | v100/davinci_task.cc:100, v200_base/davinci_task.cc:32 | v100, v200_base | task_manager.cc:1102-1104, task_manager_david.cc:303-305 |
| AICORE/AIVEC/AICPU | printErrorInfo | PrintErrorInfoForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:1412 | 基础 | task_manager.cc:1211-1213, task_manager_david.cc:369-371 |
| AICORE/AIVEC/AICPU | setResult | SetResultForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:397 | v100 | task_manager.cc:1194-1196 |
| AICORE/AIVEC/AICPU | setStarsResult | SetStarsResultForDavinciTask | davinci_kernel_task.h | v100/davinci_task.cc:152, v200_base/davinci_task.cc:92 | v100, v200_base | task_manager.cc:1239-1241, task_manager_david.cc:399-401 |
| AICORE/AIVEC/AICPU | waitAsyncCpComplete | WaitAsyncCopyCompleteForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:1027 | v100 | task_manager.cc:1086-1088 |
| 通用 | helper | TransDavinciTaskToVectorCore | task_info.hpp | davinci_kernel_task.cc:383 | 基础 | context.cc |
| 通用 | helper | CheckMixKernelValid | task_info.hpp | davinci_kernel_task.cc:208 | 基础 | aix_c.cc, context.cc |
| 通用 | helper | GetSchemMode | davinci_kernel_task.h | davinci_kernel_task.cc:219 | 基础 | stream.cc, davinci_kernel_task.cc, device_error_proc.cc |
| 通用 | helper | GetAICpuQos | task_info.hpp | davinci_kernel_task.cc:457 | 基础 | davinci_kernel_task.cc, v200_base/aix_sqe_common_proc.cc |
| 通用 | helper | SetPcTrace | task_info.hpp | davinci_kernel_task.cc:417 | 基础 | 待确认调用方 |
| AICPU | helper | FillKernelLaunchPara | task_info.hpp | davinci_kernel_task.cc:634 | 基础 | model.cc, aicpu_err_msg.cc |
| AICPU | helper | ParseExtendInfo | task_info.hpp | davinci_kernel_task.cc:1088 | 基础 | davinci_kernel_task.cc |
| AICPU | helper | GetFirstExtendInfoForAicpuTask | davinci_kernel_task.h | davinci_kernel_task.cc:1136 | 基础 | davinci_kernel_task.cc |
| AICPU | helper | GetKernelNameForAiCpu | davinci_kernel_task.h | davinci_kernel_task.cc:1245 | 基础 | davinci_kernel_task.cc |
| AICPU | helper | GetSoNameForAiCpu | davinci_kernel_task.h | davinci_kernel_task.cc:1251 | 基础 | davinci_kernel_task.cc |
| AICPU | helper | PrintAicpuErrorInfo | - | davinci_kernel_task.cc:1257(static) | 基础 | davinci_kernel_task.cc |
| AICPU | helper | CheckArgsSize | - | davinci_kernel_task.cc:1051(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ConstructAICoreSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:884 | 基础 | memory_task.cc, davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ConstructFftsMixSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:814 | v100 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | FillFftsMixSqeForDavinciTask | davinci_kernel_task.h | feature/ffts/davinci_kernel_task.cc:70 | v100 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | FillFftsPlusMixSqeSubtask | davinci_kernel_task.h | feature/ffts/davinci_kernel_task.cc:48 | v100 | feature/ffts/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ShowDavinciTaskMixDebug | davinci_kernel_task.h | feature/ffts/davinci_kernel_task.cc:28 | 基础 | memory_task.cc, davinci_kernel_task.cc |
| 通用 | helper | PreCheckTaskErr | task_info.hpp | davinci_kernel_task.cc:1505 | 基础 | v100/davinci_task.cc, v200_base/davinci_task.cc |
| 通用 | helper | CheckErrPrint | davinci_kernel_task.h | davinci_kernel_task.cc:1487 | 基础 | v100/davinci_task.cc, v200_base/davinci_task.cc, davinci_kernel_task.cc |
| 通用 | helper | GetTaskKernelName | task.hpp | davinci_kernel_task.cc:1551 | 基础 | v100/device_error_proc.cc, v200_base/device_error_proc.cc |
| AICORE/AIVEC | helper | GetMixCtxInfo | task_info.hpp | davinci_kernel_task.cc:1308 | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetArgsInfo | task_info.hpp | davinci_kernel_task.cc:1334 | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | HandleSimtPrintErrorInfo | - | davinci_kernel_task.cc:1373 | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | IsAiCoreMemErrorCode | - | davinci_kernel_task.cc:1499(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | CheckBlockDim | - | davinci_kernel_task.cc:280(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetCoreType | - | davinci_kernel_task.cc:241(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | CheckCoreLimit | - | davinci_kernel_task.cc:230(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | SetFftsTypeByFuncType | - | davinci_kernel_task.cc:422(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ConstructFFTSPlusFFTSType | - | davinci_kernel_task.cc:439(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetQosMasterTypeForCtx | - | davinci_kernel_task.cc:463(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | UpdateQosCfgInFftsCtx | - | davinci_kernel_task.cc:480(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetQosMasterTypeForSqe | - | davinci_kernel_task.cc:842(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | UpdateQosCfgInAicoreSqe | - | davinci_kernel_task.cc:859(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | FillFftsAicAivCtxForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:505 | 基础 | memory_task.cc, davinci_kernel_task.cc |
| AICORE/AIVEC | helper | DavinciTaskInitCommon | - | davinci_kernel_task.cc:44(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | AicTaskInitCommon | - | davinci_kernel_task.cc:57(static) | 基础 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | RuntimeDevMemAlloc | - | davinci_kernel_task.cc:660(static) | v100 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | AllocFftsMixDescMemForDavinciTask | - | davinci_kernel_task.cc:671(static) | v100 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | DavinciFftsPlusTaskPoolH2D | - | davinci_kernel_task.cc:688(static) | v100 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | DavinciFftsPlusTaskNormalH2D | - | davinci_kernel_task.cc:703(static) | v100 | davinci_kernel_task.cc |
| AICORE/AIVEC | helper | UpdateDavidAICoreSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:49, v201/aix_task_to_sqe.cc:57 | v200, v201 | stars_david.cc:675 |
| AICPU | helper | UpdateDavidAICpuSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:54, v201/aix_task_to_sqe.cc:62 | v200, v201 | model_graph_task_v200_base.cc:33 |
| AICPU | helper | UpdateDavidAICpuControlSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:59, v201/aix_task_to_sqe.cc:68 | v200, v201 | stars_david.cc:620,841 |
| AICPU | helper | ConstructDavidAICpuSqeForDavinciTaskBase | stars_david.hpp | v200_base/aix_sqe_common_proc.cc:87 | v200_base | v200/aix_task_to_sqe.cc:23, v201/aix_task_to_sqe.cc:23 |
| AICPU | helper | MapAicpuErrorCodeForFastRecovery | - | v200_base/davinci_task.cc:62 | v200_base | davinci_kernel_task.cc |

## 扫描文件清单

| 文件名 | 路径 | 作用说明 | 版本状态 |
|---|---|---|---|
| davinci_kernel_task.cc | core/src/task/task_info/davinci_kernel_task.cc | 任务函数实现（核心） | 待重构 |
| davinci_kernel_task.cc | feature/ffts/davinci_kernel_task.cc | FFTS相关任务函数实现 | 待重构 |
| davinci_kernel_task.h | core/src/task/inc/davinci_kernel_task.h | 任务函数头文件声明 | 待重构 |
| task_info.hpp | core/inc/task/task_info.hpp | 任务信息结构体及taskInit声明 | 待重构 |
| task_manager.cc | core/src/task/task_info/task_manager.cc | v100注册入口 | 保留 |
| task_manager_david.cc | core/src/task/task_info/task_manager_david.cc | David注册入口 | 保留 |
| stars_david.cc | core/src/task/v200_base/stars_david.cc | David toDavidSqe注册入口 | 保留 |
| davinci_task.cc | core/src/task/v100/davinci_task.cc | v100平台任务函数实现 | 保留 |
| davinci_task.cc | core/src/task/v200_base/davinci_task.cc | v200_base平台任务函数实现 | 保留 |
| aix_task_to_sqe.cc | core/src/task/v200/aix_task_to_sqe.cc | v200 AICPU SQE构造 | 保留 |
| aix_task_to_sqe.cc | core/src/task/v201/aix_task_to_sqe.cc | v201 AICPU SQE构造 | 保留 |
| aix_sqe_common_proc.cc | core/src/task/v200_base/aix_sqe_common_proc.cc | v200_base AICPU SQE公共处理 | 保留 |
| memory_task.cc | core/src/task/task_info/memory/memory_task.cc | 内存任务（公共模块） | 保留 |
| ffts_task.cc | feature/ffts/ffts_task.cc | FFTS任务实现 | 保留 |
| task_info.hpp | core/inc/task/task_info.hpp | 任务信息头文件 | 待重构 |
| davinci_kernel_task.h | core/src/task/inc/davinci_kernel_task.h | 任务函数头文件 | 待重构 |

## 现状问题总结

### 头文件问题
- `task_info.hpp` 中声明了需要迁移的 taskInit 函数（AicpuTaskInit, AicTaskInit, AicTaskInitV2）
- `davinci_kernel_task.h` 中声明了多个需要按版本拆分的函数

### 函数分层问题
- 通用函数（如 PrintErrorInfoForDavinciTask, PreCheckTaskErr）散落在 davinci_kernel_task.cc 中，未明确归属
- v100 专用函数（如 ConstructAicAivSqeForDavinciTask, ConstructAICpuSqeForDavinciTask）与基础函数混在同一文件
- feature/ffts/davinci_kernel_task.cc 包含 v100 专用 Mix 相关函数（FillFftsMixSqeForDavinciTask, FillFftsPlusMixSqeSubtask）

### 调用链问题
- AicTaskInitV2 仅被 v200_base 专用 API aix_c.cc 调用，但定义在公共文件 davinci_kernel_task.cc 中
- ConstructDavidAICpuSqeForDavinciTask 存在 v200/v201 两个版本，通过同名多实现区分
- DavinciTaskUnInit 和 DoCompleteSuccessForDavinciTask 存在 v100/v200_base 两个版本

### CMake问题
- davinci_kernel_task.cc 位于 core/src/task/task_info/ 目录，与 v100/v200_base 目录分离
- feature/ffts/davinci_kernel_task.cc 位于 feature 目录，需确认 CMake 归属
