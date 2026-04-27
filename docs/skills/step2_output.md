# Step 2 设计方案输出

## 目录结构设计

```
core/src/task/task_info/davinci/
├── davinci_kernel_task.cc          # 基础函数（所有版本共用）
├── davinci_kernel_task_v100.cc     # v100专用函数
├── davinci_kernel_task_v200_base.cc # v200_base专用函数
├── davinci_kernel_task_v200.cc     # v200专用函数（从v200/aix_task_to_sqe.cc迁移）
└── davinci_kernel_task_v201.cc     # v201专用函数（从v201/aix_task_to_sqe.cc迁移）
```

## 头文件调整

| 头文件 | 内容 |
|---|---|
| task/inc/davinci_kernel_task.h | 基础函数声明（所有版本共用） |
| task/inc/task_info_v100.h | v100专用函数声明 |
| core/inc/sqe/v200_base/stars_david.hpp | v200_base/v200/v201/David专用函数声明 |

## 任务函数指针重构表

| 任务类型 | 函数指针 | 函数类型 | 头文件 | 源文件 | 版本 | 注册或调用文件 | 重构后头文件 | 重构后源文件 |
|---|---|---|---|---|---|---|---|---|
| AICORE/AIVEC/AICPU | taskInit | AicpuTaskInit | task_info.hpp | davinci_kernel_task.cc:121 | 基础 | aicpu_stars.cc, aicpu_starsv2.cc, context.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | taskInit | AicTaskInit | task_info.hpp | davinci_kernel_task.cc:138 | 基础 | aix_c.cc, context.cc, kernel_utils.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | taskInit | AicTaskInitV2 | task_info.hpp | davinci_kernel_task.cc:180 | v200_base | aix_c.cc | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |
| AICORE/AIVEC/AICPU | toCommand | ToCommandBodyForAicAivTask | davinci_kernel_task.h | davinci_kernel_task.cc:313 | 基础 | task_manager.cc:889-890 | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | toCommand | ToCommandBodyForAicpuTask | davinci_kernel_task.h | davinci_kernel_task.cc:353 | 基础 | task_manager.cc:888 | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC/AICPU | toDavidSqe | ConstructDavidAicAivSqeForDavinciTask | stars_david.hpp | stars_david.cc:754(static) | v200_base | stars_david.cc:901-902 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |
| AICPU | toDavidSqe | ConstructDavidAICpuSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:21 | v200 | stars_david.cc:900 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200.cc |
| AICPU | toDavidSqe | ConstructDavidAICpuSqeForDavinciTask | stars_david.hpp | v201/aix_task_to_sqe.cc:21 | v201 | stars_david.cc:900 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v201.cc |
| AICORE/AIVEC | toSqe | ConstructAicAivSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:1013 | v100 | task_manager.cc:969-970 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICPU | toSqe | ConstructAICpuSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:722 | v100 | task_manager.cc:968 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC/AICPU | taskUnInit | DavinciTaskUnInit | davinci_kernel_task.h | v100/davinci_task.cc:142 | v100 | task_manager.cc:1055-1057 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC/AICPU | taskUnInit | StarsV2DavinciTaskUnInit | stars_david.hpp | v200_base/davinci_task.cc:46 | v200_base | task_manager_david.cc:339-341 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |
| AICORE/AIVEC/AICPU | doCompleteSucc | DoCompleteSuccessForDavinciTask | davinci_kernel_task.h | v100/davinci_task.cc:100 | v100 | task_manager.cc:1102-1104 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC/AICPU | doCompleteSucc | StarsV2DoCompleteSuccessForDavinciTask | stars_david.hpp | v200_base/davinci_task.cc:32 | v200_base | task_manager_david.cc:303-305 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |
| AICORE/AIVEC/AICPU | printErrorInfo | PrintErrorInfoForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:1412 | 基础 | task_manager.cc:1211-1213, task_manager_david.cc:369-371 | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC/AICPU | setResult | SetResultForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:397 | v100 | task_manager.cc:1194-1196 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC/AICPU | setStarsResult | SetStarsResultForDavinciTask | davinci_kernel_task.h | v100/davinci_task.cc:152 | v100 | task_manager.cc:1239-1241 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC/AICPU | setStarsResult | SetStarsResultForDavinciTask | davinci_kernel_task.h | v200_base/davinci_task.cc:92 | v200_base | task_manager_david.cc:399-401 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |
| AICORE/AIVEC/AICPU | waitAsyncCpComplete | WaitAsyncCopyCompleteForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:1027 | v100 | task_manager.cc:1086-1088 | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| 通用 | helper | TransDavinciTaskToVectorCore | task_info.hpp | davinci_kernel_task.cc:383 | 基础 | context.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | CheckMixKernelValid | task_info.hpp | davinci_kernel_task.cc:208 | 基础 | aix_c.cc, context.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | GetSchemMode | davinci_kernel_task.h | davinci_kernel_task.cc:219 | 基础 | stream.cc, davinci_kernel_task.cc, device_error_proc.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | GetAICpuQos | task_info.hpp | davinci_kernel_task.cc:457 | 基础 | davinci_kernel_task.cc, v200_base/aix_sqe_common_proc.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | SetPcTrace | task_info.hpp | davinci_kernel_task.cc:417 | 基础 | 待确认调用方 | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | FillKernelLaunchPara | task_info.hpp | davinci_kernel_task.cc:634 | 基础 | model.cc, aicpu_err_msg.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | ParseExtendInfo | task_info.hpp | davinci_kernel_task.cc:1088 | 基础 | davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | GetFirstExtendInfoForAicpuTask | davinci_kernel_task.h | davinci_kernel_task.cc:1136 | 基础 | davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | GetKernelNameForAiCpu | davinci_kernel_task.h | davinci_kernel_task.cc:1245 | 基础 | davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | GetSoNameForAiCpu | davinci_kernel_task.h | davinci_kernel_task.cc:1251 | 基础 | davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | PrintAicpuErrorInfo | - | davinci_kernel_task.cc:1257(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICPU | helper | CheckArgsSize | - | davinci_kernel_task.cc:1051(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ConstructAICoreSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:884 | 基础 | memory_task.cc, davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ConstructFftsMixSqeForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:814 | v100 | davinci_kernel_task.cc | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | FillFftsMixSqeForDavinciTask | davinci_kernel_task.h | feature/ffts/davinci_kernel_task.cc:70 | v100 | davinci_kernel_task.cc | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | FillFftsPlusMixSqeSubtask | davinci_kernel_task.h | feature/ffts/davinci_kernel_task.cc:48 | v100 | feature/ffts/davinci_kernel_task.cc | task/inc/task_info_v100.h | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | ShowDavinciTaskMixDebug | davinci_kernel_task.h | feature/ffts/davinci_kernel_task.cc:28 | 基础 | memory_task.cc, davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | PreCheckTaskErr | task_info.hpp | davinci_kernel_task.cc:1505 | 基础 | v100/davinci_task.cc, v200_base/davinci_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | CheckErrPrint | davinci_kernel_task.h | davinci_kernel_task.cc:1487 | 基础 | v100/davinci_task.cc, v200_base/davinci_task.cc, davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| 通用 | helper | GetTaskKernelName | task.hpp | davinci_kernel_task.cc:1551 | 基础 | v100/device_error_proc.cc, v200_base/device_error_proc.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetMixCtxInfo | task_info.hpp | davinci_kernel_task.cc:1308 | 基础 | davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetArgsInfo | task_info.hpp | davinci_kernel_task.cc:1334 | 基础 | davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | HandleSimtPrintErrorInfo | - | davinci_kernel_task.cc:1373 | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | IsAiCoreMemErrorCode | - | davinci_kernel_task.cc:1499(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | CheckBlockDim | - | davinci_kernel_task.cc:280(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetCoreType | - | davinci_kernel_task.cc:241(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | CheckCoreLimit | - | davinci_kernel_task.cc:230(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | SetFftsTypeByFuncType | - | davinci_kernel_task.cc:422(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | ConstructFFTSPlusFFTSType | - | davinci_kernel_task.cc:439(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetQosMasterTypeForCtx | - | davinci_kernel_task.cc:463(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | UpdateQosCfgInFftsCtx | - | davinci_kernel_task.cc:480(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | GetQosMasterTypeForSqe | - | davinci_kernel_task.cc:842(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | UpdateQosCfgInAicoreSqe | - | davinci_kernel_task.cc:859(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | FillFftsAicAivCtxForDavinciTask | davinci_kernel_task.h | davinci_kernel_task.cc:505 | 基础 | memory_task.cc, davinci_kernel_task.cc | task/inc/davinci_kernel_task.h | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | DavinciTaskInitCommon | - | davinci_kernel_task.cc:44(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | AicTaskInitCommon | - | davinci_kernel_task.cc:57(static) | 基础 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task.cc |
| AICORE/AIVEC | helper | RuntimeDevMemAlloc | - | davinci_kernel_task.cc:660(static) | v100 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | AllocFftsMixDescMemForDavinciTask | - | davinci_kernel_task.cc:671(static) | v100 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | DavinciFftsPlusTaskPoolH2D | - | davinci_kernel_task.cc:688(static) | v100 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | DavinciFftsPlusTaskNormalH2D | - | davinci_kernel_task.cc:703(static) | v100 | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task_v100.cc |
| AICORE/AIVEC | helper | UpdateDavidAICoreSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:49 | v200 | stars_david.cc:675 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200.cc |
| AICORE/AIVEC | helper | UpdateDavidAICoreSqeForDavinciTask | stars_david.hpp | v201/aix_task_to_sqe.cc:57 | v201 | stars_david.cc:675 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v201.cc |
| AICPU | helper | UpdateDavidAICpuSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:54 | v200 | model_graph_task_v200_base.cc:33 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200.cc |
| AICPU | helper | UpdateDavidAICpuSqeForDavinciTask | stars_david.hpp | v201/aix_task_to_sqe.cc:62 | v201 | model_graph_task_v200_base.cc:33 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v201.cc |
| AICPU | helper | UpdateDavidAICpuControlSqeForDavinciTask | stars_david.hpp | v200/aix_task_to_sqe.cc:59 | v200 | stars_david.cc:620,841 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200.cc |
| AICPU | helper | UpdateDavidAICpuControlSqeForDavinciTask | stars_david.hpp | v201/aix_task_to_sqe.cc:68 | v201 | stars_david.cc:620,841 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v201.cc |
| AICPU | helper | ConstructDavidAICpuSqeForDavinciTaskBase | stars_david.hpp | v200_base/aix_sqe_common_proc.cc:87 | v200_base | v200/aix_task_to_sqe.cc:23, v201/aix_task_to_sqe.cc:23 | core/inc/sqe/v200_base/stars_david.hpp | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |
| AICPU | helper | MapAicpuErrorCodeForFastRecovery | - | v200_base/davinci_task.cc:62 | v200_base | davinci_kernel_task.cc | - | core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc |

## CMake修改方案

| CMake文件 | 修改内容 |
|---|---|
| core/src/task/CMakeLists.txt | 新增 `task_info/davinci/davinci_kernel_task.cc` 等5个源文件 |
| core/src/task/CMakeLists.txt | 移除 `task_info/davinci_kernel_task.cc` 原路径引用 |
| feature/ffts/CMakeLists.txt | 移除 `davinci_kernel_task.cc`（函数已迁移到core） |
| core/src/task/CMakeLists.txt | 移除 `v200/aix_task_to_sqe.cc`（迁移到davinci目录） |
| core/src/task/CMakeLists.txt | 移除 `v201/aix_task_to_sqe.cc`（迁移到davinci目录） |
