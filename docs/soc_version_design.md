# 1 文档前序

# 2 概述

# 3 功能设计实现

## 3.1 CANN分组件代码开源/接口开放

### 3.1.1 功能概述

本文档主要用于描述CANN各组件进行soc version代码优化的设计

| 属性 | 内容 |
| --- | --- |
| 编号 | CANN Eco 2.0 V100R001C11\_SF\_01\_027 |
| 目录 | 34 |
| 标题 | CANN分组件代码开源/接口开放 |
| 处理 | 支持客户基于CANN提供开放接口和部分开源代码，自主开发Ascend C算子、丰富Ascend C高阶API、定制HCCL集合通信算法及维测增强、定制GE图优化；以及基于Driver源码开展特定昇腾芯片域产品形态的第三方OS/CPU适配 |
| 规格(通用) | 支持客户基于CANN提供开放接口和部分开源代码，自主开发Ascend C算子、丰富Ascend C高阶API、定制HCCL集合通信算法及维测增强、定制GE图优化；以及基于Driver源码开展特定昇腾芯片域产品形态的第三方OS/CPU适配 |
| 规格(版本特有) | GE开源开放，支持客户在图编译、图执行层面的定制优化(C20) |
| 约束(通用) | ASL 3-8包算子开源范围跟随OBP版本；ABL驱动中的板级驱动现阶段仅限推理芯片310B、310P |
| 约束(版本特有) | NA |
| 输入 | |
| 输出 | |

#### 3.1.1.1 socVersion优化背景

1. 当前CANN各组件3~8包里大量使用了socVersion的全名或者截断后的字符串进行相关特性判断，导致即使在同一代芯片系列里，每新增一款PG芯片，相关领域就要到处排查加socversion白名单
2. 如果芯片对外商用名称要修改，或者芯片要出海白牌化。相关领域要铺天盖地的修改并重新编译，工作量巨大简直就是灾难，还有包间兼容性问题
3. 开源开放后，外界看到我们代码里各种socVersion判断，没有一个清晰的判断根因，也会各种吐槽

之前在A5上PG相关需求开发遇到的痛点问题有：

1. A5每新增一款PG型号芯片，CANN内部组件，包括上层框架PTA和MS都要配套增加该PG型号的白名单
2. DV100和DV120属于同一代际芯片，但是由于bailu和HBM3差异导致芯片带宽速率差异很大，导致算子tiling逻辑中需要差异化处理，当前算子代码中是根据DV100和DV120的socversion来识别的
3. 芯片改名或敏感字整改，排查发现各组件大量使用旧的socversion，修改工作量巨大。之前A3改名各组件单独拉分支修改了2个月。

### 3.1.2 实现思路

#### 3.1.2.1 CUDA的实现思路

在 CUDA 中，GPU Name、Architecture（架构）和 Compute Capability（计算能力）是描述 GPU 特性的三个不同层次的概念：

**GPU Name（GPU 名称）**

这是 GPU 的市场名称和具体型号，用于产品识别和市场定位。

- 示例：NVIDIA GeForce RTX 4090、NVIDIA A100、NVIDIA Tesla V100
- 特点：
  - 消费者友好的命名
  - 包含产品系列和具体型号
  - 主要用于硬件识别和产品定位

**Architecture（架构）**

这是 GPU 的微架构设计代际，代表核心设计理念和主要特性。

- 示例：
  - Ampere (GA10x) - RTX 30系列, A100
  - Ada Lovelace (AD10x) - RTX 40系列
  - Hopper (GH100) - H100
  - Volta (GV100) - V100
  - Turing (TU10x) - RTX 20系列
- 特点：
  - 定义基本计算单元设计
  - 引入新的硬件特性（如 Tensor Cores, RT Cores）
  - 决定内存层次结构设计

**Compute Capability（计算能力）**

这是具体的版本号，精确描述硬件功能和限制，是编程时最重要的技术指标。

#### 3.1.2.2 CANN的优化思路

CANN socVersion优化的思路如下：

1. 将代码中socVersion的字符串判断转换为业务上真正依赖的芯片能力、核架构或软件能力。
2. 禁止业务流程中直接使用socVersion字符串。
3. 将芯片提供的硬件能力、核架构、软件能力定义到platformInfo中的Ascendxxx.ini中，并通过platformInfo提供的API查询对应的芯片能力

层级目录：

```
ace
└── npuruntime
    └── runtime
        └── platform
            └── platform_config
                ├── Ascend035B.ini
                ├── Ascend310B1.ini
                └── Ascend310B2.ini
```

当前Ascendxxx.ini中包含了该芯片的关键IP的数量、版本等信息：

```ini
[version]
SoC_version=Ascend910B4
Short_SoC_version=Ascend910B
AIC_version=AIC-C-220
CCEC_AIC_version=dav-c220-cube
CCEC_AIV_version=dav-c220-vec
CCEC_CUBE_version=dav-c220-cube
CCEC_VECTOR_version=dav-c220-vec
Compiler_aicpu_support_os=true
Arch_type=4

[SoCInfo]
ai_core_cnt=20
cube_core_cnt=20
vector_core_cnt=40
ai_cpu_cnt=6
```

4. 各领域需要梳理与socversion相关的字符串、目录名、芯片宏等

以下为从Ascendxxx.ini中读取芯片规格的大致流程：

```cpp
// 从Runtime获取当前芯片型号名
const char * socVersion = aclrtGetSocName();

// 初始化芯片数据库，将安装包中的ini配置读入到内存
fe::PlatformInfoManager::Instance().InitializePlatformInfo();

// 根据socVersion获取platformInfo对象
fe::OptionalInfos optInfos;
fe::PlatFormInfos platInfos;
fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, platInfos, optInfos);

// 从platformInfo对象中读出ini中所关心的芯片能力
platInfos->GetPlatformRes("SoCInfo", "ai_core_cnt", num);
```

本次优化后，要达到以下目的：

> 后续有新增/修改soc\_version的场景，设计上不需要修改的组件，如果仍要修改，自己通过问题单解决

### 3.1.3 增量SR清单

本功能相关的增量SR：

| 系统需求编号 | 系统需求 | 系统需求描述 |
| --- | --- | --- |
| SF\_01\_022\_SR\_0018 | CANN Eco SocVersion重构优化功能 | CANN Eco SocVersion重构优化功能，对于开源代码中的SocVersion相关要素通过抽象能力、架构编码等要素进行等价替换。保证开源代码与SocVersion相解耦，提升代码稳定性、可维护性。 |
| SF\_01\_068\_SR\_0002 | SocVersion相关代码重构优化 | 背景：当前CANN各组件3~8包里大量使用了socVersion的全名或者截断后的字符串进行相关特性判断，导致即使在同一代芯片系列里，每新增一款PG芯片，相关领域就要到处排查加socversion白名单，适配工作量巨大。处理：各领域梳理业务代码中使用soc version的地方，将soc version的判断转换为对芯片架构、硬件能力的判断 |
| SF\_03\_004\_SR\_0021 | 【毕昇编译器】HostDevice异构编译 | Host和Device的异构编译需求分解 |

| 系统需求编号 | 系统需求标题 | 系统需求描述 |
| --- | --- | --- |
| Milan-ASL V100R001C23\_SF\_01\_027\_SR\_0019(1) | 【开源开放】DFX支持开源开放整改 | DFX开源开放，支持客户下载构建DFX组件，并为其他组件开源提供开放DFX接口 |
| CANN Eco 2.0 V100R001C11\_SF\_01\_027\_SR\_0021 | 【开源开放】driver支持开源开放整改 | driver开源开放，支持客户下载构建driver组件，并为其他组件开源提供开放driver接口。driver全量开源开放的需求 |
| Milan-ASL V100R001C23\_SF\_01\_027\_SR\_0017(1) | ACL开源开放整改 | ACL开源开放整改 |
| CANN Eco 2.0 V100R001C11\_SF\_01\_027\_SR\_0029 | [开源开放] Dflow,UDF组件开源开放 | Dflow，udf开源开放 |
| Milan-ASL V100R001C22\_SF\_01\_027\_SR\_0012(1)(1) | 【开源开放】GE支持开源开放整改 | 1）GE解除编译态对runtime的依赖；2）GE调用的rts内部接口相应整改为可对外开放的接口；3）GE开源代码解除对experiment接口依赖，只依赖CANN包和公共头文件即可编译构建，涉及仓air、air(ge\_dev)、air(fe\_dev)、acl、metadef、cann-graph-engine。 |
| CANN Eco 2.0 V100R001C11\_SF\_12\_002\_SR\_0008 | Dataflow开源 | 配合CANN软件开源策略将Dataflow功能开源 |
| CANN Eco 2.0 V100R001C11\_SF\_01\_027\_SR\_0023 | 【开源开放】媒体模块支持开源开放整改 | 媒体模块开源开放，支持客户下载构建媒体组件，并为其他组件开源提供开放媒体接口的开源开放需求 |
| CANN Eco 2.0 V100R001C11\_SF\_01\_027\_SR\_0016 | 【开源开放】Runtime支持开源开放整改 | Runtime全量开源开放的需求 |
| CANN Eco 2.0 V100R001C11\_SF\_01\_027\_SR\_0008 | 【开源开放】支持客户定制集合通信算法和维测增强 | HCCL重构与详细设计，支持分阶段定向开源；开源部分与接口开放部分（平台、保密算法）的分仓分目录设计；系统工程支持联合构建 |

### 3.1.4 实现设计

各领域排查计划表：<https://onebox.huawei.com/v/524ce2f6655a24539224e52030d41434?type=1>

各领域优化后的情况如下：

| 领域 | SE | 新增场景（PG规格）是否需要修改 | 修改原因说明 | 修改场景（字符串修改）是否需要修改 | 修改原因说明 | 新代纪场景（DV121、DV200）是否需要修改 | 修改原因说明 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| DRV | 唐贵金 | 否 | NA | 否 | NA | 是 | 驱动根据芯片宏隔离不同代际芯片实现，芯片宏由CI工程定义，发生变更需要修改makefile |
| BIOS | 杨钦帝 | 是 | 新增场景必然需要在弹性配置文件中新增规格。 | 是 | 弹性配置文件中包含字符串 | 是 | 不同代际PG粒度、规格均不同，需要修改代码和弹性配置文件，但是逻辑框架不需要修改 |
| IMP | 郝中豪 | 否 | NA | 否 | NA | 是 | 根据芯片宏隔离不同代际芯片实现，芯片宏由CI工程定义，发生变更需要修改makefile |
| HSM | 林诗雯 | 否 | NA | 否 | NA | 是 | 根据芯片宏隔离不同代际芯片实现，芯片宏由CI工程定义，发生变更需要修改编译脚本 |
| EulerOS | 陈骏 | 是 | 涉及DTS，需要描述芯片硬件规格信息 | 否 | NA | 是 | 1、涉及DTS，需要描述芯片硬件规格信息；2、内核config与ESL/FPGA有关；3、makefile涉及芯片宏隔离 |
| TeeOS | 王聪 | 否 | NA | 否 | NA | 是 | 涉及不同芯片寄存器的读写 |
| LiteOS | 陈高森 | 否 | NA | 否 | NA | 是 | 涉及不同芯片寄存器的读写 |
| UB驱动 | 王美玲 | 否 | NA | 否 | NA | | |
| MAMI | 姚成 | 否 | NA | 否 | NA | 是 | 根据BIOS上报的一个代表不同芯片版本的数字来识别特性差异 |
| RTS | 刘斌 | 否 | NA | 否 | NA | 是 | 需要识别新代际芯片的调度架构差异 |
| platformInfo | 刘斌 | 是 | 新增芯片ini文件 | 是 | 修改芯片ini文件里的soc version字符串 | 是 | 新增芯片ini文件 |
| AICPU | 汤磊 | 否 | NA | 否 | NA | 是 | 仅遗留一个调压算子涉及芯片硬件 |
| DVPP | 吕晶华 | 否 | NA | 否 | NA | 否 | |
| 框架(ACL/GE/FE/HIXL/...) | 盛楠/程媛 | 否 | NA | 否 | NA | 是 | 需要识别新代际芯片npu-arch区分软件特性。 |
| ASC | 汪凯 | 否 | NA | 否 | NA | 是 | 工程、工具入口需要兼容 |
| PyPTO | 田宏民 | 是 | 前仿真场景下config opt需要传入soc version，不能依赖Runtime包 | 是 | 前仿真场景下config opt需要传入soc version，不能依赖Runtime包 | 是 | 新增适配芯片不同硬件架构以及调度等能力 |
| 编译器 | 许鹏 | 否 | NA | 否 | NA | 是 | 适配新代际的核架构 |
| 基础算子 | 林海强 | 否 | NA | 是 | 1. 算子原型注册接口OpAICoreDef::AddConfig接口(ASC)，仍然使用soc version作为入参；2. md文档等客户资料需要体现芯片名；3. 少量编译脚本涉及 | 是 | 1. 适配新代际的核架构；2. 算子原型注册；3. md等资料；4. 编译脚本 |
| 融合算子 | 尹千德 | 否 | NA | 否 | NA | 是 | 需要适配新代际芯片的核架构 |
| HCCL | 颜业峰 | 否 | NA | 否 | NA | 是 | 需要适配新代际芯片的互联形式 |
| Memory | 陆晓春 | 是 | 涉及PG规格里的内存相关适配 | 否 | NA | 是 | 涉及新代际芯片的内存相关适配 |
| LP/QoS/AO | 屈明广 | 否 | NA | 否 | NA | 是 | 适配新代际芯片的硬件寄存器 |
| 日志&工具 | 袁江 | 否 | NA | 否 | NA | 是 | 不同代际profiling能力不同，代码通过文件隔离，通过编译宏区分 |
| CI | 赵迎东 | 否 | NA | | | 是 | |
| AMCT | 姚广修 | 否 | NA | 否 | NA | 是 | AMCT需要识别新代际芯片的量化能力差异 |

#### 3.1.4.1 SF\_01\_022\_SR\_0018 算子领域实现设计

##### 3.1.4.1.1 背景

存量代码中，针对不同的芯片，由于各个芯片之间的能力、外部算子需求不同，因此不同的芯片经常会走不同的代码分支。存量代码中通过`GetCurrentPlatformInfo().GetSocVersion()`等方式，获取当前芯片SocVersion，随后通过SocVersion进行代码流程控制。

存在问题：芯片在发布前后可能涉及芯片名的变更。若芯片名发生变化，需要对已经开发好的代码中的soc version进行修改，不允许出现代码中的芯片名与对外芯片名不对应的情况（代码开源，代码与外部可见芯片名不同不方便理解、开发）。由于芯片型号判断在代码中广泛存在，若一旦出现芯片改名，对于开发、测试都会带来巨大的工作量。

当前事务：910\_95需要改名为950(分为950DT和910PR两种)。此次芯片名修改，需要对代码中全量出现了相关字段的交付件进行修改。为了避免后续出现类似的霰弹式修改的问题，降低芯片改名带来的工作量，希望在修改的同时，使用比芯片名更加稳定的字段或信息，用来做芯片流程控制。

痛点：

1. A5每新增一款PG型号芯片，CANN内部组件，包括上层框架PTA和MS都要配套增加该PG型号的白名单
2. 芯片改名或敏感字整改，排查发现各组件大量使用旧的socversion，修改工作量巨大。之前A3改名各组件单独拉分支修改了2个月。

##### 3.1.4.1.2 现状

**代码分析**

搜索br\_hisi\_trunk\_ai分支的全量代码，通过正则表达式`["']?[a-zA-Z0-9:_]*(?<!\d)910_?95[a-zA-Z0-9:_]*["']?`，进行全量搜索，共可以搜索到25703处代码涉及910\_95这样的代码片段；其中，按照不同的符号划分，可以搜索到1026种符号。具体数据如下：910\_95符号数据算子领域涉及的代码量较大，并且涉及的场景较多，需要分场景选用合适的整改策略。

**文件分析**

当前文件中，仍然存在部分文件名带有910\_95字样，需要将其进行整改，具体涉及的文件列表如下：

asl/ops路径：

```
./ops/built-in/repo_manager_bank/data/built_in/op/Ascend910_9599
./ops/built-in/repo_manager_bank/data/built_in/op/Ascend910_9599/unified_bank/Ascend910_9599_36_AiCore_Conv2DV2_runtime_kb.json
./ops/built-in/repo_manager_bank/data/built_in/op/Ascend910_9589
./ops/built-in/repo_manager_bank/data/built_in/op/Ascend910_9589/unified_bank/Ascend910_9589_32_AiCore_Conv2DV2_runtime_kb.json
./ops/built-in/repo_manager_bank/data/built_in/op/Ascend910_9589/unified_bank/Ascend910_9589_32_AiCore_Conv3DV2_runtime_kb.json
./cann/ops/pooling/avg_pool3_d/op_host/config/ascend910_95
./cann/ops/pooling/avg_pool3_d_grad/op_host/config/ascend910_95
./cann/ops/math/non_finite_check/op_host/config/ascend910_95
./cann/ops/math/histogram_v2/op_host/config/ascend910_95
./cann/ops/math/is_inf/op_host/config/ascend910_95
./cann/ops/math/repeat_interleave_grad/op_host/config/ascend910_95
./cann/ops/math/lin_space/op_host/config/ascend910_95
./cann/ops/conversion/pad_v3/op_host/config/ascend910_95
./cann/ops/conversion/pad/op_host/config/ascend910_95
./cann/ops/quant/dynamic_block_quant/op_host/config/ascend910_95
./cann/ops/norm/batch_norm/op_host/config/ascend910_95
./cann/ops/built-in/tbe/op_info_cfg/ai_core/ascend910_95
./cann/ops/built-in/tbe/op_info_cfg/ai_core/ascend910_95/aic-ascend910_95-ops-info.ini
./cann/ops/built-in/tests/ut/graph_fusion/ai_core/fusion_pass_stub/Ascend910_9591.ini
./cann/ops/built-in/kernel/binary_config/ascend910_95
./cann/ops/mc2/communication_and_computation/all_gather_matmul_v2/op_host/config/ascend910_95
./cann/ops/mc2/communication_and_computation/matmul_reduce_scatter_v2/op_host/config/ascend910_95
./cann/ops/index/scatter_pa_cache/op_host/config/ascend910_95
./cann/ops/index/scatter_pa_kv_cache/op_host/config/ascend910_95
./cann/ops/index/masked_select_v3/op_host/config/ascend910_95
./cann/ops/index/gather_pa_kv_cache/op_host/config/ascend910_95
./cann/ops/index/linear_index_v2/op_host/config/ascend910_95
```

ops路径：

```
./ops-cv/image/upsample_linear1d/op_host/config/ascend910_95
./ops-cv/image/upsample_bicubic2d_grad/op_host/config/ascend910_95
./ops-cv/image/upsample_bicubic2d/op_host/config/ascend910_95
./ops-cv/image/upsample_nearest2d_grad/op_host/config/ascend910_95
./ops-transformer/moe/moe_init_routing/op_host/config/ascend910_95
./ops-transformer/moe/moe_re_routing/op_host/config/ascend910_95
./ops-transformer/moe/moe_finalize_routing_v2/op_host/config/ascend910_95
./ops-transformer/moe/moe_init_routing_v2_grad/op_host/config/ascend910_95
./ops-transformer/moe/moe_finalize_routing_v2_grad/op_host/config/ascend910_95
./ops-transformer/moe/moe_gating_top_k_softmax/op_host/config/ascend910_95
./ops-transformer/moe/moe_init_routing_v3/op_host/config/ascend910_95
./ops-transformer/moe/moe_compute_expert_tokens/op_host/config/ascend910_95
./ops-transformer/moe/moe_init_routing_quant_v2/op_host/config/ascend910_95
./ops-transformer/moe/moe_gating_top_k/op_host/config/ascend910_95
./ops-transformer/moe/moe_gating_top_k_softmax_v2/op_host/config/ascend910_95
./ops-transformer/gmm/grouped_matmul/op_host/op_api/aclnn_grouped_matmul_910_95_checker.h
./ops-transformer/gmm/grouped_matmul/op_host/op_api/aclnn_grouped_matmul_weight_quant_910_95_checker.h
./ops-transformer/gmm/grouped_matmul/op_host/op_api/aclnn_grouped_matmul_weight_quant_910_95_checker.cpp
./ops-transformer/gmm/grouped_matmul/op_host/op_api/aclnn_grouped_matmul_910_95_checker.cpp
./ops-transformer/mc2/allto_allv_grouped_mat_mul/op_host/config/ascend910_95
./ops-transformer/mc2/moe_distribute_combine_v2/op_host/config/ascend910_95
./ops-transformer/mc2/moe_distribute_combine/op_host/config/ascend910_95
./ops-transformer/mc2/matmul_all_reduce/op_host/config/ascend910_95
./ops-transformer/mc2/matmul_all_reduce/op_host/op_tiling/arch35/quant_matmul_all_reduce_tiling_910_95.h
./ops-transformer/mc2/matmul_all_reduce/op_host/op_tiling/arch35/quant_matmul_all_reduce_tiling_910_95.cpp
./ops-transformer/mc2/matmul_all_reduce/op_host/op_tiling/arch35/matmul_all_reduce_tiling_910_95.cpp
./ops-transformer/mc2/matmul_all_reduce/op_host/op_tiling/arch35/weight_quant_matmul_all_reduce_tiling_910_95.h
./ops-transformer/mc2/matmul_all_reduce/op_host/op_tiling/arch35/matmul_all_reduce_tiling_910_95.h
./ops-transformer/mc2/matmul_all_reduce/op_host/op_tiling/arch35/weight_quant_matmul_all_reduce_tiling_910_95.cpp
./ops-transformer/mc2/3rd/mat_mul_v3/op_host/config/ascend910_95
./ops-transformer/mc2/3rd/batch_mat_mul_v3/op_host/config/ascend910_95
./ops-transformer/mc2/moe_distribute_dispatch_v2/op_host/config/ascend910_95
./ops-transformer/mc2/grouped_mat_mul_allto_allv/op_host/config/ascend910_95
./ops-transformer/mc2/moe_distribute_dispatch/op_host/config/ascend910_95
./ops-transformer/posembedding/apply_rotary_pos_emb/op_host/config/ascend910_95
./ops-transformer/posembedding/rotary_position_embedding_grad/op_host/config/ascend910_95
./ops-transformer/posembedding/rotary_position_embedding/op_host/config/ascend910_95
./ops-nn/foreach/foreach_mul_scalar/op_host/config/ascend910_95
./ops-nn/foreach/foreach_div_scalar_list/op_host/config/ascend910_95
./ops-nn/foreach/foreach_non_finite_check_and_unscale/op_host/config/ascend910_95
./ops-nn/foreach/foreach_sqrt/op_host/config/ascend910_95
./ops-nn/foreach/foreach_addcmul_scalar/op_host/config/ascend910_95
./ops-nn/foreach/foreach_norm/op_host/config/ascend910_95
./ops-nn/foreach/foreach_lerp_scalar/op_host/config/ascend910_95
./ops-nn/foreach/foreach_add_scalar/op_host/config/ascend910_95
./ops-nn/foreach/foreach_mul_scalar_list/op_host/config/ascend910_95
./ops-nn/pooling/avg_pool3_d/op_host/config/ascend910_95
./ops-nn/pooling/adaptive_avg_pool3d/op_host/config/ascend910_95
./ops-nn/pooling/avg_pool3_d_grad/op_host/config/ascend910_95
./ops-nn/activation/gelu_quant/op_host/config/ascend910_95
./ops-nn/activation/ge_glu_grad_v2/op_host/config/ascend910_95
./ops-nn/activation/ge_glu_v2/op_host/config/ascend910_95
./ops-nn/activation/swi_glu_grad/op_host/config/ascend910_95
./ops-nn/activation/swi_glu/op_host/config/ascend910_95
./ops-nn/matmul/transpose_batch_mat_mul/op_host/config/ascend910_95
./ops-nn/matmul/mat_mul_v3/op_host/config/ascend910_95
./ops-nn/matmul/mat_mul_v3/examples/test_aclnn_matmul_weight_nz_910_95.cpp
./ops-nn/matmul/batch_mat_mul_v3/op_host/config/ascend910_95
./ops-nn/matmul/gemm_v3/op_host/config/ascend910_95
./ops-nn/matmul/fused_mat_mul/op_host/config/ascend910_95
./ops-nn/matmul/weight_quant_batch_matmul_v2/op_host/config/ascend910_95
./ops-nn/matmul/quant_batch_matmul_v4/op_host/config/ascend910_95
./ops-nn/matmul/quant_batch_matmul_v4/examples/test_aclnn_quant_matmul_v5_910_95.cpp
./ops-nn/matmul/quant_batch_matmul_v4/examples/test_aclnn_quant_matmul_v5_910_95_float.cpp
./ops-nn/matmul/quant_batch_matmul_v3/op_host/config/ascend910_95
./ops-nn/matmul/quant_batch_matmul_v3/examples/test_aclnn_quant_matmul_v3_910_95.cpp
./ops-nn/matmul/quant_batch_matmul_v3/examples/test_aclnn_quant_matmul_v4_910_95.cpp
./ops-nn/quant/dynamic_quant_v2/op_host/config/ascend910_95
./ops-nn/quant/dynamic_block_quant/op_host/config/ascend910_95
./ops-nn/quant/quantize/op_host/config/ascend910_95
./ops-nn/quant/ascend_quant_v2/op_host/config/ascend910_95
./ops-nn/quant/dynamic_quant/op_host/config/ascend910_95
./ops-nn/quant/trans_quant_param_v2/op_host/config/ascend910_95
./ops-nn/quant/dequant_swiglu_quant/op_host/config/ascend910_95
./ops-nn/loss/cross_entropy_loss_grad/op_host/config/ascend910_95
./ops-nn/loss/cross_entropy_loss/op_host/config/ascend910_95
./ops-nn/norm/add_rms_norm_dynamic_quant/op_host/config/ascend910_95
./ops-nn/norm/layer_norm_grad_v3/op_host/config/ascend910_95
./ops-nn/norm/batch_norm_v3/op_host/config/ascend910_95
./ops-nn/norm/add_rms_norm_quant/op_host/config/ascend910_95
./ops-nn/norm/add_layer_norm/op_host/config/ascend910_95
./ops-nn/norm/group_norm_grad/op_host/config/ascend910_95
./ops-nn/norm/add_layer_norm_quant/op_host/config/ascend910_95
./ops-nn/norm/rms_norm/op_host/config/ascend910_95
./ops-nn/norm/inplace_add_rms_norm/op_host/config/ascend910_95
./ops-nn/norm/kv_rms_norm_rope_cache/op_host/config/ascend910_95
./ops-nn/norm/layer_norm_v4/op_host/config/ascend910_95
./ops-nn/norm/rms_norm_grad/op_host/config/ascend910_95
./ops-nn/norm/group_norm_silu/op_host/config/ascend910_95
./ops-nn/norm/add_rms_norm/op_host/config/ascend910_95
./ops-nn/norm/add_rms_norm_cast/op_host/config/ascend910_95
./ops-nn/vfusion/scaled_masked_softmax_grad_v2/op_host/config/ascend910_95
./ops-nn/vfusion/scaled_masked_softmax_v2/op_host/config/ascend910_95
./ops-nn/optim/apply_adam_w_v2/op_host/config/ascend910_95
./ops-nn/conv/conv3d_v2/op_host/config/ascend910_95
./ops-nn/index/embedding_dense_grad_v2/op_host/config/ascend910_95
./ops-nn/index/scatter_elements_v2/op_host/config/ascend910_95
./ops-nn/index/linear_index_v2/op_host/config/ascend910_95
./ops-nn/index/repeat_interleave_grad/op_host/config/ascend910_95
./ops-math/math/grouped_bias_add_grad/op_host/config/ascend910_95
./ops-math/math/non_finite_check/op_host/config/ascend910_95
./ops-math/math/histogram_v2/op_host/config/ascend910_95
./ops-math/math/is_inf/op_host/config/ascend910_95
./ops-math/math/pows/op_host/config/ascend910_95
./ops-math/math/is_finite/op_host/config/ascend910_95
./ops-math/math/lin_space/op_host/config/ascend910_95
./ops-math/conversion/masked_select_v3/op_host/config/ascend910_95
```

##### 3.1.4.1.3 方案

算子领域涉及的代码量较大，并且涉及的场景较多，需要分场景选用合适的整改策略。

###### 3.1.4.1.3.1 策略一：使用芯片能力判断

各个芯片间，存在能力差异，这些差异会影响到代码的流程、tiling逻辑等等。

当前代码中，存在着通过判断SocVersion来在代码中硬编码芯片能力的情况。对于这类代码，应该使用ini的配置信息，利用接口`fe::PlatFormInfos::GetPlatformRes`访问对应的ini文件，以此获取芯片能力。

芯片能力所在目录（黄区代码）：

```
ace/npuruntime/runtime/platform/platform_configrts
```

现有接口：

```cpp
bool PlatFormInfos::GetPlatformRes(const std::string &label, const std::string &key, std::string &val)
```

新增接口：

**OpBase**

```cpp
// ace/npuruntime/nnopbase/composite_op/utils/platform.cpp
bool PlatformInfo::GetPlatformRes(std::string &label, std::string &key, std::string &val);
```

**AscendC**

```cpp
bool PlatformAscendC::GetPlatformRes(std::string &label, std::string &key, std::string &val);
```

以上两个接口，都是直接调用`PlatFormInfos::GetPlatformRes`。

**适用场景**

代码中的不同分支逻辑与芯片底层能力直接挂钩，不涉及特性适配节奏等问题。

**案例**

```cpp
void ResetBaseDefault(const MatmulV3CompileInfo &compileInfo, const MatMulV3Args &args, MatMulV3RunInfo &runInfo)
{
    ...
    runInfo.baseM = BASIC_BLOCK_SIZE_128;
    ...
}

void ResetBase91095(const MatmulV3CompileInfo &compileInfo, const MatMulV3Args &args, MatMulV3RunInfo &runInfo)
{
    ResetBaseDefault(compileInfo, args, runInfo);
    runInfo.baseM = BASIC_BLOCK_SIZE_256;
    runInfo.singleCoreM = runInfo.baseM;
}

void MatMulV3TilingHelper::ResetBase(const MatmulV3CompileInfo &compileInfo, const MatMulV3Args &args,
                                     MatMulV3RunInfo &runInfo)
{
    auto iter = (ResetBaseFuncMap.find(compileInfo.socVersion) == ResetBaseFuncMap.end())
                    ? ResetBaseDefault
                    : ResetBaseFuncMap.at(compileInfo.socVersion);
    iter(compileInfo, args, runInfo);
}
```

这里使用SocVersion来决定runInfo的取值情况。对于不同的芯片，baseM取值不同（91095为256，其他为128）。

实际上，这里的baseM、baseN、baseK等取值，与芯片的L0C的大小是直接相关的，不同的L0C对于baseM、baseN、baseK的取值各有不同（当前算子仅涉及128K和256K两种大小的芯片L0C）。

而ini文件中，已经保存了各个芯片的L0C大小的信息：

```ini
[AICoreSpec]
cube_freq=1650
cube_m_size=16
cube_n_size=16
cube_k_size=16
vec_calc_size=128
10_a_size=65536
10_b_size=65536
10_c_size=262144
11_size=524288
fb0_size=4096
fb1_size=2048
fb2_size=0
fb3_size=0
bt_size=4096
smask_buffer=0
ub_size=253952
ubbblock_size=32
ubbank_size=4096
ubbank_num=16
ubsubbank_num=64
ubburst_in_one_block=32
ubbank_group_num=8
support_fixpipe=1
sparsity=0
10a_layout_zN=1
vector_reg_width=256
predicate_reg_width=32
wide_reg_width=768
```

利用芯片底层能力，可以修改为：

```cpp
...

#define L0C_SIZE_128K 131072
#define L0C_SIZE_256K 262144

void MatMulV3TilingHelper::ResetBase(const MatmulV3CompileInfo &compileInfo, const MatMulV3Args &args,
                                     MatMulV3RunInfo &runInfo)
{
    if (compileInfo.l0_c_size == L0C_SIZE_256K) {
        ResetBase91095(compileInfo, args, runInfo);
    } else {
        ResetBaseDefault(compileInfo, args, runInfo);
    }
}

void MatmulV3BaseTiling::InitCompileInfo()
{
    ...
    // MatmulV3CompileInfo需要增加新的成员：l0_c_size，并赋值
    MatmulV3CompileInfo compileInfo;
    std::string l0_c_size;
    if (ascendcPlatform.GetPlatformRes("AICoreSpec", "l0_c_size", l0_c_size)) {
        compileInfo.l0_c_size = L0C_SIZE_128K;
    } else {
        compileInfo.l0_c_size = stoi(l0_c_size);
    }
    compileInfo = ascendcPlatform.GetPlatformRes("AICoreSpec", "l0_c_size",
    ...
}
```

**反例**

算子代码中，与算子开发节奏、实现方式相关的代码，不应该使用芯片底层能力来进行判断。

###### 3.1.4.1.3.2 策略二：使用架构编码

在代码中，并不是所有的使用SocVersion的场景都与底层芯片能力相挂钩。例如：算子开发迭代计划，由于外部诉求的情况，某个新的算子A只需要在910B以上芯片支持，其他芯片不需要支持；TBE等历史原因，某个算子，老的芯片在TBE上实现了，新的芯片在AscendC上实现，这个时候需要根据SocVersion来判断芯片应该走哪一套逻辑等等。

对于以上不能使用芯片能力来解释的代码，可以使用架构编码来进行流程判断。

相对于SocVersion，芯片的架构编码更不容易变动，因此，在代码流程中，使用架构编码是更合适的做法。

芯片架构编码可以参考：AI核架构编号统计

**新增接口**

**rts**

统一提供NpuArch的枚举：

```cpp
enum class NpuArch : public uint32_t {
    DAV_1000 = 1000,     //
    DAV_1001 = 1001,     // 1980
    DAV_1999 = 1999,
    DAV_2000 = 2000,     //
    DAV_2002 = 2002,     // 1951
    DAV_2102 = 2102,     // 1951 PG2
    DAV_2201 = 2202,     // 1971、1981
    DAV_3000 = 3000,     //
    DAV_3002 = 3002,     // 1911
    DAV_3102 = 3102,     // 1951lite
    DAV_3510 = 3510,     // david v100、david v120
    DAV_4000 = 4000,     //
    DAV_5000 = 5000,     //
    DAV_9000 = 9000,     //
    DAV_RESV = 0xFFFF
};
```

**OpBase**

```cpp
NpuArch PlatformAscendC::GetNpuArch(void);
```

**AscendC**

```cpp
NpuArch PlatformAscendC::GetNpuArch(void);
```

上述两个接口是给算子开发过程中使用。其实现方式是调用rts的`PlatFormInfos::GetPlatformRes`接口，访问ini文件中的npu\_arch编码信息（后续会新增）。

**适用场景**

与芯片能力无关，与算子开发节奏等相关的代码。

```cpp
// asl/ops/cann/ops/activation/leaky_relu_grad/op_host/op_api/aclnn_leaky_relu_backward.cpp

static const std::initializer_list<DataType> ASCEND910_DTYPE_DTYPE_SUPPORT_LIST = {
    DataType::DT_FLOAT, DataType::DT_FLOAT16, DataType::DT_DOUBLE};

static const std::initializer_list<DataType> ASCEND910B_DTYPE_DTYPE_SUPPORT_LIST = {
    DataType::DT_FLOAT, DataType::DT_FLOAT16, DataType::DT_DOUBLE, DataType::DT_BF16};

static const std::initializer_list<DataType>& GetDtypeSupportList()
{
    if (GetCurrentPlatformInfo().GetSocVersion() == SocVersion::ASCEND910B ||
        GetCurrentPlatformInfo().GetSocVersion() == SocVersion::ASCEND910_93 ||
        GetCurrentPlatformInfo().GetSocVersion() == SocVersion::ASCEND910_95) {
        return ASCEND910B_DTYPE_DTYPE_SUPPORT_LIST;
    } else {
        return ASCEND910_DTYPE_DTYPE_SUPPORT_LIST;
    }
}
```

上述代码表示`relu_backward`算子在不同的芯片上支持的DTYPE类型有差别。在910B及以上版本，支持BF16类型，其他的芯片仅支持F16和DOUBLE类型。由于算子是否支持某个数据类型，除了与芯片底层能力相关之外，与我们算子的开发计划紧密相关（不能排除某个芯片能力上支持BF16，但是在芯片开发节奏上，我们认为当前算子不需要这款芯片支持这个数据类型），因此，这里不适合使用芯片能力作为代码分支判断依据。

这里我们使用架构宏来进行替代。修改后的代码为：

```cpp
// asl/ops/cann/ops/activation/leaky_relu_grad/op_host/op_api/aclnn_leaky_relu_backward.cpp

static const std::initializer_list<DataType> DTYPE_DTYPE_SUPPORT_LIST = {
    DataType::DT_FLOAT, DataType::DT_FLOAT16, DataType::DT_DOUBLE};

static const std::initializer_list<DataType> DTYPE_DTYPE_SUPPORT_LIST_WITH_BF16 = {
    DataType::DT_FLOAT, DataType::DT_FLOAT16, DataType::DT_DOUBLE, DataType::DT_BF16};

static const std::initializer_list<DataType>& GetDtypeSupportList()
{
    npu_arch = GetCurrentPlatformInfo().GetNpuArch();
    if (npu_arch == NpuArch::DAV_2201 || npu_arch == NpuArch::DAV_3510) {
        return DTYPE_DTYPE_SUPPORT_LIST_WITH_BF16;
    } else {
        return DTYPE_DTYPE_SUPPORT_LIST;
    }
}
```

注意：`ASCEND910B_DTYPE_DTYPE_SUPPORT_LIST`及`ASCEND910_DTYPE_DTYPE_SUPPORT_LIST`也应去掉SocVersion信息。

###### 3.1.4.1.3.3 策略三：直接替换成950

顾名思义，对于某些场景下，需要直接将代码中出现的910\_95替换成950。

**新增接口**

对于代码中已有的SocVersion的枚举值，需要做如下枚举值定义变更：

**OpBase**

```cpp
// ace/npuruntime/inc/nnopbase/opdev/platform.h
enum class SocVersion {
    ASCEND910 = 0,
    ASCEND910B,
    ASCEND910_93,
    ASCEND910_95,
    ASCEND950 = ASCEND910_95,  // 注意：新增的950枚举的值与910_95完全一致，方便整改的时候独立修改上库
    ASCEND910E,
    ASCEND310,
    ASCEND310P,
    ASCEND310B,
    ASCEND310C,
    ASCEND610LITE,
    RESERVED_VERSION = 99999
};
```

**AscendC**

```cpp
// atc/opcompiler/ascendc_compiler/framework/include/utils/tiling/platform/platform_ascendc.h
enum class SocVersion {
    ASCEND910 = 0,      // Ascend910A, Ascend910B
    ASCEND910B,          // Ascend910B1~4, Ascend910B2C, Ascend910_93 Serials
    ASCEND310P,          // Ascend310P1, Ascend310P3
    ASCEND310B,          // Ascend310B1, Ascend310B2, Ascend310B3, Ascend310B4
    ASCEND910_95,        // ASCEND910_95, __DAV_C310__
    ASCEND950 = ASCEND910_95,  // ASCEND950, __DAV_C310__。注意：新增的950枚举的值与910_95完全一致，方便整改的时候独立修改上库
    ASCEND910_55,        // Ascend910_55, __DAV_310R6__
    AS31XM1,
    ASCEND031,
    ASCEND035,
    ASCEND310,
    ASCEND610,
    ASCEND610Lite,
    ASCEND910_93,
    BS9SX1A,
    BS9SX2A,
    HI3796CV300CS,
    HI3796CV300ES,
    MC61AM21A,
    MC62CM12A,
    SD3403,
    KIRINX90,
    KIRIN9010,
    KIRIN9020,
    KIRIN_RESERVED1,
    RESERVED_VERSION = 99999
};
```

注意：上述新增的950的枚举值需要显式赋值成与已有的910\_95的枚举值一致，这样可以在后续的整改中，互相解耦，分开上库代码。在整改完毕后，再删除910\_95的枚举值。具体开发顺序：

1. 新增枚举，并赋值与老的枚举值一致
2. 代码替换，整改
3. 整改完毕，删除老的枚举

**适用场景**

1. 对于客户面资料、用户常用接口等，由于需要保证用户的可理解性，保证用户编码体验的一致性，可以仍然保留使用SOC VERSION作为流程、接口入参。如：md文档、客户面可见接口等。
2. 对于与芯片而非芯片架构紧密相关的代码片段，允许仍然使用SocVersion。如：测试用例中，针对某个芯片专门编写的测试用例，在命名的时候使用了SocVersion，这个情况下，仍然保留使用SocVersion。

##### 3.1.4.1.4 整改计划

需求涉及范围：代码、工程、用例、资料、文件/目录名。

由于算子的代码量大，涉及整改内容多，对于SocVersion的整改，可以分为两个阶段：

**12.30前：**

1. 全量代码、目录不得出现910\_95字样。
2. 对于开源代码，能使用策略一/二的尽量使用，策略三需要谨慎使用。
3. 开源代码中其他的芯片的SocVersion（如910B/910\_93等）应改尽改。

**12.30后：** 各开发组有规划的继续清理剩余的SocVersion（包括非开源代码）。

#### 3.1.4.2 SF\_01\_068\_SR\_0002 AscendC实现设计

**背景描述**

- david的soc version将910\_95修改为950RP/950DT
- david的soc version改名910\_95涉及改动代码量多，需要将非强依赖soc version的特性修改掉，避免后续因soc version发生变动而进行修改

**场景分析**

Ascend910\_95修改为Ascend950PR

图3-1 这个地方表格错乱

Ascend910\_95修改为Ascend950DT

**DV100芯片最终版本**

| 规格 | 算力 | 内存容量 | L2容量 | 内存带宽 | 名称 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| BIN0 | 547T | 128G | 128M | 1.6TB/s | Ascend950OPR 9599 | 备用、样片 |
| | | 96G | 128M | 1.6TB/s | Ascend950OPR 959a | 弃用 |
| | | 112G | 128M | 1.4TB/s | Ascend950OPR 959b | 弃用 |
| | | 128G | 128M | 1.6TB/s | Ascend950OPR 9589 | 备用、样片 |
| | | 96G | 128M | 1.6TB/s | Ascend950OPR 958a | 弃用 |
| | | 112G | 128M | 1.4TB/s | Ascend950OPR 958b | 弃用 |
| BIN1-2 | 486T | 112G | 112M | 1.4TB/s | Ascend950PR 958b | 中心卡/server |
| | | 84G | 112M | 1.4TB/s | Ascend950PR 958c | 弃用 |
| | | 96G | 112M | 1.2TB/s | Ascend950PR 958d | 弃用 |
| | | 128G | 128M | 1.6TB/s | Ascend950PR 9579 | 中心卡/server |
| | | 96G | 128M | 1.6TB/s | Ascend950PR 957a | 弃用 |
| | | 112G | 112M | 1.4TB/s | Ascend950PR 957b | 弃用 |
| BIN2-1 | 425T | 112G | 112M | 1.4TB/s | Ascend950PR 957b | 备用、AG bailu |
| | | 84G | 112M | 1.4TB/s | Ascend950PR 957c | 边缘卡/server |
| | | 96G | 96M | 1.2TB/s | Ascend950PR 957d | 回片用 |
| BIN3-3 | | 16G | 16M | 0.2TB/s | Ascend950PR 950z | 回片工程用 |

图3-2

**DV120芯片最终版本**

| 规格 | 算力 | 内存容量 | L2容量 | 内存带宽 | 名称 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| BIN0 | 547T | 144G | 128M | 4.2TB/s | Ascend950DT 9591 | POD |
| | | 96G | 128M | 4.2TB/s | Ascend950DT 9592 | 备用 |
| | | 96G | 128M | 3.2TB/s | Ascend950DT 9595 | 弃用 |
| | | 64G | 128M | 3.2TB/s | Ascend950DT 9596 | 弃用 |
| BIN1-1 | 486T | 144G | 128M | 4.2TB/s | Ascend950DT 9581 | 备用 |
| | | 96G | 128M | 4.2TB/s | Ascend950DT 9582 | POD/server |
| | | 96G | 128M | 3.2TB/s | Ascend950DT 9585 | 弃用 |
| | | 64G | 128M | 3.2TB/s | Ascend950DT 9586 | 弃用 |
| BIN1-2 | 486T | 126G | 112M | 3.67TB/s | Ascend950DT 9583 | 弃用 |
| | | 84G | 112M | 3.67TB/s | Ascend950DT 9584 | POD |
| | | 84G | 112M | 2.8TB/s | Ascend950DT 9587 | 备用 |
| | | 56G | 112M | 2.8TB/s | Ascend950DT 9588 | 弃用 |
| BIN2-1 | 425T | 144G | 128M | 4.2TB/s | Ascend950DT 9571 | 弃用 |
| | | 96G | 128M | 4.2TB/s | Ascend950DT 9572 | server |
| | | 96G | 128M | 3.2TB/s | Ascend950DT 9575 | 备用 |
| | | 64G | 128M | 3.2TB/s | Ascend950DT 9576 | 弃用 |
| BIN2-2 | 425T | 126G | 112M | 3.67TB/s | Ascend950DT 9573 | 弃用 |
| | | 84G | 112M | 3.67TB/s | Ascend950DT 9574 | server |
| | | 84G | 112M | 2.8TB/s | Ascend950DT 9577 | 备用 |
| | | 56G | 112M | 2.8TB/s | Ascend950DT 9578 | 备用，暂不开发 |

- 删除无效的Ascend910：ASCEND910\_55(solomon), // Ascend910\_55, \_\_DAV\_310R6\_\_
- 需要注意npu-arch与soc version不是一一对应，910\_93没有映射成910B的场景需要使用soc version

| 内部代号 | 原命名规范的芯片名称 | 昇腾计算IPMT决策的新规范 | 考虑复用知识库最终命名（全字段）ATC，知识库，DSMI使用 | 最终命名（表示系列的字段）算子，信息库，DRV内部 | NPU\_ARCH |
| --- | --- | --- | --- | --- | --- |
| 1910 | Ascend310 | 不涉及 | Ascend310 | Ascend310 | 已废弃 |
| 1980 AG（32核1G） | Ascend910/Ascend910A | 不涉及 | Ascend910A | Ascend910 | 1001 |
| 1980 PG（30核0.9G） | Ascend910B | 不涉及 | Ascend910B | Ascend910 | 1001 |
| 1980 AG 提频（32核1.1G） | Ascend910ProA | 不涉及 | Ascend910ProA | Ascend910 | 1001 |
| 1980 PG 提频（30核1.22G） | Ascend910ProB | 不涉及 | Ascend910ProB | Ascend910 | 1001 |
| 1980 AG 超频（32核1.22G） | Ascend910PremiumA | 不涉及 | Ascend910PremiumA | Ascend910 | 1001 |
| DC1951AG | Ascend710A/Ascend710Pro | Ascend 310P1 | Ascend310P1 | Ascend310P | 2002 |
| DC1951AG高功耗（10核，1.08GHz） | Ascend710A | Ascend 310P2 | Ascend310P1 | Ascend310P | 2002 |
| DC1951PG（10核，1.08GHz） | Ascend710B/Ascend710 | Ascend 310P3 | Ascend310P3 | Ascend310P | 2002 |
| DC1951PG高功耗（8核，1.08GHz） | Ascend710B | Ascend 310P4 | Ascend310P3 | Ascend310P | 2002 |
| DC1951 PG高功耗 降频（8核，1.08GHz） | | Ascend 310P5 | Ascend310P3 | Ascend310P | 2002 |
| DC1951PG降频（8核，800GHz） | | | Ascend310P5 | Ascend310P | 2002 |
| DC1951PG降频（8核，0.55GHz） | | | Ascend310P7 | Ascend310P | 2002 |
| 1911 20T,1.8G CPU | Ascend320 | Ascend 310B1 | Ascend310B1 | Ascend310B | 3002 |
| 1911 20T,1.8G CPU,无ISP | Ascend320 | Ascend 310B2 | Ascend310B1 | Ascend310B | 3002 |
| 1911 20T,1.6G CPU | Ascend320 | Ascend 310B3 | Ascend310B1 | Ascend310B | 3002 |
| 1971 25核 1.85G（1.8T 192M） | Ascend920PremiumA | Ascend 910B1 | Ascend910B1 | Ascend910B | 2201 |
| 1971 24核 1.8G（1.8T 192M） | Ascend920ProA | Ascend 910B2 | Ascend910B2 | Ascend910B | 2201 |
| 1971 24核 1.8G（1.8T 192M） | Ascend920ProA | Ascend 910B2 | Ascend910B2C | Ascend910B | 2201 |
| 1971 20核 1.8G（1.6T 192M） | Ascend920ProC | Ascend 910B3 | Ascend910B3 | Ascend910B | 2201 |
| 1971 20核 1.5G（0.8T 96M） | Ascend920C | Ascend 910B4 | Ascend910B4 | Ascend910B | 2201 |
| 1971 20核 1.5G（1.6T 192M） | Ascend920C | Ascend 910B4 | Ascend910B4-1 | Ascend910B | 2201 |
| 1981 50核 1.85G 1.8T | | Ascend 910C1 | Ascend910\_9391 | Ascend910\_93 | 2201 |
| 1981 50核 1.85G 1.6T | | Ascend 910C1 | Ascend910\_9392 | Ascend910\_93 | 2201 |
| 1981 48核 1.8G 1.8T | | Ascend 910C2 | Ascend910\_9381 | Ascend910\_93 | 2201 |
| 1981 48核 1.8G 1.6T | | Ascend 910C2 | Ascend910\_9382 | Ascend910\_93 | 2201 |
| 1981 40核 1.8G 1.6T | | Ascend 910C3 | Ascend910\_9372 | Ascend910\_93 | 2201 |
| 1981 40核 1.63G 1.6T（168M L2） | | Ascend 910C4 | Ascend910\_9362 | Ascend910\_93 | 2201 |
| MDC1951 | Ascend610 | MDC产品 | Ascend610 | Ascend610 | 2002 |
| MDC1951 PG2 | Ascend615 | MDC产品 | BS9SX1AA | BS9SX1A | 2102 |
| MDC1951 PG2的PG | Ascend615B | MDC产品 | BS9SX1AB | BS9SX1A | 2102 |
| MDC1951 PG2的bindown 100T | Ascend615C | MDC产品 | BS9SX1AC | BS9SX1A | 2102 |
| MDC 1951Lite | 不应该存在 | MDC产品 | MC61AM21AA和BS9SX2AA | MC61AM21A和BS9SX2A | 3102 |
| 1911MDC | 不应该存在 | MDC产品 | AS31XM1 | AS31XM1 | 3002 |
| 1952 | | MDC产品 | MC62CM12AA | MC62CM12A | 5102 |
| 1952 PG | | MDC产品 | MC62CM12AB | MC62CM12A | 5102 |
| David | | | | | 3510 |

**规格约束**

**实现思路**

1. Kernel侧通过NPU\_ARCH区分
2. Host侧区分解耦SOC\_VERSION
   - 2.1 运行时通过获取soc version，使能Platform能力
   - 2.2 通过NPU\_ARCH区分资源，Platform提供芯片的资源能力接口，如：核数
3. 工程、工具入口保持兼容继续使用soc version

编译时runtime包一定会存在。

这里是思维导图。需要查看原始设计文档。

**目标：** 是否可以使用NPU\_ARCH替代，之前的SocVersion兼容性怎么处理？是否可以同步修改为NPU\_ARCH

- npu-smi：支持npu arch的查询，David驱动会是最新，能支持
- 融合编译/bisheng：npu-arch、npu-soc

**Kernel调试工程**

- ASCENDXXX\_LIST 标识编译架构
- ascend\_runtime NPU\_ARCH

**标准算子工程**

- OpDef `this->AICore().Addconfig("ascend910b")`
- nnopbase/aclnn `rtGetSocVersion`/`rtGetNpuArch`
- TilingContext
- Platform `GetSocVersion` enum SocVersion
- 新增NPU\_ARCH查询接口
- TilingFunc 通过芯片类型计算资源
- 算子信息库

**AscendC编码**

- 基础API/高阶API NPU\_ARCH
- TilingFunc中使用 NPU\_ARCH

**算子工具**

- model仿真库：路径涉及，调整为NPU\_ARCH目录，优先使用NPU\_ARCH没有调整为SOC\_VERSION
- 孪生调试：路径涉及，调整为NPU\_ARCH目录
- msopgen：创建需要涉及soc version，CMakePresets.json ASCEND\_COMPUTE\_UNIT
- msobjdump op\_compiler

**总结**

| 类别 | 说明 |
| --- | --- |
| 芯片类型路径 | |
| 芯片编译架构 | |
| 芯片支持的能力 | 支持的数据类型 |
| 支持的特性 | 如ffts |
| 支持的资源大小 | UB |
| 核数 | |
| 带宽 | |

**实现设计**

**算子工程**

**融合编译**

`--npu-soc` 支持David的soc version的编译，需要提交JDC否？

**kernel直调工程**

样例修改：https://gitee.com/ascend/samples/tree/master/operator/ascendc/0_introduction/0_helloworld

```bash
bash run.sh -v [SOC_VERSION]
```

host\_config.cmake：

```cmake
set(ascend910b_list ascend910b1 ascend910b2 ascend910b2c ascend910b3 ascend910b4 ascend910b4-1 ascend910_9391 ascend910_9381 ascend910_9372 ascend910_9392 ascend910_9382 ascend910_9362)
set(ascend910_list  ascend910a ascend910proa ascend910b ascend910prob ascend910premiuma)
set(ascend310p_list ascend310p1 ascend310p3 ascend310p5 ascend310p7 ascend310p3vir01 ascend310p3vir02 ascend310p3vir04 ascend310p3vir08)
set(ascend310b_list ascend310b1 ascend310b2 ascend310b3 ascend310b4)
set(ascend910_95_list ascend910_9599 ascend910_9589 ascend910_958b ascend910_957b ascend910_957d ascend910_950z ascend910_958a)
set(ascend910_55_list ascend910_5591)
set(all_product ${ascend910b_list} ${ascend910_list} ${ascend310p_list} ${ascend910_95_list} ${ascend910_55_list})
if(NOT DEFINED SOC_VERSION)
    message(FATAL_ERROR "SOC_VERSION value not set.")
endif()
string(TOLOWER "${SOC_VERSION}" _LOWER_SOC_VERSION)
if(_LOWER_SOC_VERSION IN_LIST ascend910_95_list)
    set(DYNAMIC_MODE ON)
    set(BUILD_MODE   c310)
elseif(_LOWER_SOC_VERSION IN_LIST ascend910b_list)
    set(DYNAMIC_MODE ON)
    set(BUILD_MODE   c220)
elseif(_LOWER_SOC_VERSION IN_LIST ascend910_55_list)
    set(DYNAMIC_MODE ON)
    set(BUILD_MODE   310r6)
elseif(_LOWER_SOC_VERSION IN_LIST ascend910_list)
    set(BUILD_MODE   c100)
elseif(_LOWER_SOC_VERSION IN_LIST ascend310p_list)
    set(BUILD_MODE   m200)
elseif(_LOWER_SOC_VERSION IN_LIST ascend310b_list)
    set(BUILD_MODE   m300)
else()
    message(FATAL_ERROR "SOC_VERSION ${SOC_VERSION} does not support, the support list is ${all_product}")
endif()
```

**标准算子工程**

样例修改：https://gitee.com/ascend/samples/tree/master/operator/ascendc/0_introduction/10_matmul_frameworklaunch

```bash
bash install.sh -v [SOC_VERSION]
```

compile\_op.py中的get\_soc\_spec：

```python
class CommonUtility:
    @staticmethod
    def is_v220():
        """判断当前SOC版本是否为V220
        返回值:
            res: True 表示是V220版本
        """
        short_soc_version = get_soc_spec("SHORT_SOC_VERSION")
        if short_soc_version in ["Ascend910B", "Ascend910_93"]:
            return True
        return False
```

需要增加`get_npu_arch`接口。

**算子工具**

**model仿真库**

```
/usr/local/Ascend/8.5.0/tools/simulator
```

```
root@ubuntu78:/usr/local/Ascend/8.5.0/tools/simulator# ls -al
total 80
dr-xr-xr-x 20 root root 4096 Nov 1 05:19 .
dr-xr-xr-x 17 root root 4096 Nov 1 05:19 ..
lrwxrwxrwx  1 root root   11 Nov 1 05:19 AS31XMX1 -> Ascend310B1
dr-xr-xr-x  4 root root 4096 Nov 1 05:19 ascend035
dr-xr-xr-x  4 root root 4096 Nov 1 05:19 Ascend310
dr-xr-xr-x  4 root root 4096 Nov 1 05:19 Ascend310B1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310B2 -> Ascend310B1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310B3 -> Ascend310B1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310B4 -> Ascend310B1
dr-xr-xr-x  4 root root 4096 Nov 1 05:19 Ascend310P1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310P2 -> Ascend310P1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310P3 -> Ascend310P1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310P4 -> Ascend310P1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310P5 -> Ascend310P1
lrwxrwxrwx  1 root root   11 Nov 1 05:19 Ascend310P7 -> Ascend310P1
```

**孪生调试**

```cmake
set(PRODUCT_TYPE_LIST_V100_ ascend910;Ascend910A;Ascend910B;Ascend910PremiumA;Ascend910ProA;Ascend910ProB)
set(PRODUCT_TYPE_LIST_V200_ ascend610;ascend310p;Ascend310P1;Ascend310P3;Ascend310P5;Ascend310P7)
set(PRODUCT_TYPE_LIST_V220_ ascend910B1;Ascend910B1;Ascend910B2;Ascend910B2C;Ascend910B3;Ascend910B4;Ascend910B4-1;Ascend910_9391;Ascend910_9381;Ascend910_9392;Ascend910_9382;Ascend910_9372;Ascend910_9362)
set(PRODUCT_TYPE_LIST_M300_ ascend310B1;Ascend310B1;Ascend310B2;Ascend310B3;Ascend310B4)
set(PRODUCT_TYPE_LIST_M310_ ascend610Lite;Ascend610Lite)
set(PRODUCT_TYPE_LIST_M310AG_ bs9sx2aa;bs9sx2aa;bs9sx2ab)
set(PRODUCT_TYPE_LIST_M310PG_ mc61am21aa;mc61am21aa;mc61am21ab)
set(PRODUCT_TYPE_LIST_C310_ ascend910_9599;Ascend910_9599;Ascend910_9589;Ascend910_957b;Ascend910_950z;Ascend910_958b;Ascend910_958a;Ascend910_957d)
set(PRODUCT_TYPE_LIST_MC62_ mc62cm12aa;mc62cm12aa)
function(product_map str newstr)
  if("${str}" IN_LIST PRODUCT_TYPE_LIST_V100_)
    set(${newstr} "1001" PARENT_SCOPE)
  elseif("${str}" IN_LIST PRODUCT_TYPE_LIST_V220_)
    set(${newstr} "2201" PARENT_SCOPE)
  endif()
endfunction()
```

**msopgen（保留入口的soc version）**

```
msopgen gen -i {*.json} -f {framework type} -c {Compute Resource} -lan cpp -out {Output Path}
```

修改工程目录下的CMakePresets.json cacheVariables的配置项，完成工程编译相关配置：

```json
{
    "version": 1,
    "cmakeMinimumRequired": {"major": 3, "minor": 19, "patch": 0},
    "configurePresets": [
        {
            "ASCEND_COMPUTE_UNIT": {
                "type": "STRING",
                "value": "ascendxxx"
            }
        }
    ]
}
```

```
add_ops_compile_options(OpType COMPUTE_UNIT soc_version1 soc_version2 ... OPTIONS option1 option2 ...)
```

**AscendC编码**

**基础API/高阶API**

使用`__NPU_ARCH__`分隔，注意David的ARCH为3510。

**Host API**

```cpp
static ge::graphStatus TilingFunc(gert::TilingContext *context)
{
    ......
    auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
    ......
    return ge::GRAPH_SUCCESS;
}
```

tilingFunc中使用soc version：

```cpp
void GetCosMaxMinTempSize(const CosConfig& config, const ge::Shape& srcShape, const uint32_t typeSize,
                          const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue) {
    (void)typeSize;
    (void)isReuseSource;
    constexpr uint32_t alignSize = 32;
    platform_ascendc::PlatformAscendC *platform = platform_ascendc::PlatformAscendCManager::GetInstance();
    ASCENDC_HOST_ASSERT((platform != nullptr), return, "Failed to get PlatformAscendC");

    platform_ascendc::SocVersion socVersion = platform->GetSocVersion();
    ASCENDC_HOST_ASSERT((socVersion == platform_ascendc::SocVersion::ASCEND910_95 ||
                         socVersion == platform_ascendc::SocVersion::ASCEND910_55 ||
                         socVersion == platform_ascendc::SocVersion::MC62CM12A),
                        return, "Unsupported SocVersion of Cos API");

    if (config.algo == CosAlgo::POLYNOMIAL_APPROXIMATION) {
        maxValue = 0;
        minValue = 0;
    } else if (config.algo == CosAlgo::RADIAN_REDUCTION) {
        std::vector<int64_t> shapeDims = srcShape.GetDims();
        uint32_t inputSize = 1;
        for (const auto dim : shapeDims) {
            inputSize *= dim;
        }
        inputSize = (inputSize + alignSize - 1u) / alignSize * alignSize;
        maxValue = sizeof(float) * inputSize * COS_DOUBLE + COS_EXTRA_BUF;
        minValue = sizeof(float) * inputSize * COS_DOUBLE + COS_EXTRA_BUF;
    }
}
```

**OpDef（保留soc version）**

需要支持新修改的芯片的soc version：

```cpp
class AddCustom : public OpDef {
public:
    AddCustom(const char* name) : OpDef(name)
    {
        this->Input("x")
            .ParamType(REQUIRED);
        this->Input("y")
            .ParamType(REQUIRED);
        this->Output("z")
            .ParamType(REQUIRED);
        this->SetInferShape(ge::InferShape);
        this->AICore()
            .SetTiling(optiling::TilingFunc)
            .SetTilingParse(optiling::TilingPrepare)
            .SetOpSelectFormat(optiling::OpSelectFormat)
            .SetCheckSupport(optiling::CheckSupported);
        OpAICoreConfig aicConfig;
        aicConfig.DynamicCompileStaticFlag(true)
            .DynamicFormatFlag(true)
            .DynamicRankSupportFlag(true)
            .DynamicShapeSupportFlag(true)
            .NeedCheckSupportFlag(true)
            .PrecisionReduceFlag(true);
        // 注意：soc_version请替换成实际的AI处理器型号
        this->AICore().AddConfig("ascend910b", aicConfig);
    }
};
```

**PlatformAscendC**

新增接口：`PlatformAscendC::GetNpuArch`，依赖FE的platformInfo

```cpp
enum class SocVersion {
    ......
    ASCEND950PR_95,   // ASCEND910_95, __DAV_C310__
    ASCEND950DT_95,   // Ascend910_95, __DAV_C310__
    ......
};

enum class NpuArch {
    DAV1001 = 1001,     // 1980
    DAV2002 = 2002,     // 1951
    DAV2102 = 2102,     // 1951 PG2
    DAV2201 = 2202,     // 1971、1981
    DAV3002 = 3002,     // 1911
    DAV3102 = 3102,     // 1951lite
    DAV3510 = 3510,     // david v100、david v120
    DAV_RESV = 0xFFFF
};

namespace platform_ascendc {

NpuArch PlatformAscendC::GetNpuArch(void) const // 新增
{
    std::string val;
    bool ret = this->GetPlatFormInfo()->GetPlatformResWithLock(LABEL_SOC_INFO, NPU_ARCH, val);
    if (!ret) {
        PF_LOGE("get platform vector num failed, val is %s", val.c_str());
    }
    static std::map<std::string, NpuArch> convertMap = {
        ......
        {"2201", NpuArch::DAV220},
        ......
    };
    auto it = convertMap.find(val);
    if (it != convertMap.cend()) {
        return it->second;
    }
    return DAV_RESV;
}

SocVersion PlatformAscendC::GetSocVersion(void) const
{
    std::string socVersionStr;
    const auto ret = this->GetPlatFormInfo()->GetPlatformResWithLock(LABEL_VERSION, LABEL_SHORT_SOC_VERSION, socVersionStr);
    ......
    static std::map<std::string, SocVersion> convertMap = {
        ......
        {"Ascend950PR_95", SocVersion::Ascend950PR_95},
        ......
    };
    ......
    return SocVersion::RESERVED_VERSION;
}

uint32_t PlatformAscendC::GetLibApiWorkSpaceSize(void) const
{
    auto npuArch = GetNpuArch();
    if (npuArch == SocVersion::DAV_RESV) {
        PF_LOGE("get platform failed, npu arch is %d", npuArch);
        return -1;
    } else if (npuArch == NpuArch::DAV2201) {
        return WORK_SPACE_SIZE_910B;
    } else if (npuArch == NpuArch::DAV3510) {
        return WORK_SPACE_SIZE_910_95;
    }
    return WORK_SPACE_SIZE;
}

NpuArch PlatformAscendCManager::SocVersion2NpuArch(const char *socVersionStr)
{
    static std::map<std::string, SocVersion> convertMap = {
        {"Ascend310P", NpuArch::DAV},
        {"Ascend910", NpuArch::DAV1001},
        {"Ascend910B", NpuArch::DAV2201},
        {"Ascend910_93", NpuArch::DAV2201},
        {"Ascend310B", NpuArch::DAV3002},
        {"Ascend910_95", NpuArch::DAV3510},
        {"MC62CM12A", NpuArch::MC62CM12A}
    };
    const auto &iter = convertMap.find(socVersionStr);
    if (iter != convertMap.end()) {
        return iter->second;
    }
    PF_LOGE("get platform failed, convertMap do not find soc %s version", socVersionStr);
    return SocVersion::RESERVED_VERSION;
}

namespace {
#ifdef ASCEND_IS_AICPU
bool SwitchIntoShortSocVersion(const char *socVersionStr, std::string &shortSocVersion)
{
    const static std::map<std::string, std::string> convertMap = {
        {"Ascend910B1", "Ascend910B"},
        {"Ascend910B2", "Ascend910B"},
        {"Ascend910B2C", "Ascend910B"},
        {"Ascend910B3", "Ascend910B"},
        {"Ascend910B4", "Ascend910B"},
        {"Ascend910B4-1", "Ascend910B"},
        {"Ascend910_9391", "Ascend910B"},
        {"Ascend910_9381", "Ascend910B"},
        {"Ascend910_9372", "Ascend910B"},
        {"Ascend910_9392", "Ascend910B"},
        {"Ascend910_9382", "Ascend910B"},
        {"Ascend910_9362", "Ascend910B"},
        {"Ascend910A", "Ascend910"},
        {"Ascend910ProA", "Ascend910"},
        {"Ascend910B", "Ascend910"},
        {"Ascend910ProB", "Ascend910"},
        {"Ascend910PremiumA", "Ascend910"},
        {"Ascend310P1", "Ascend310P"},
        {"Ascend310P3", "Ascend310P"},
        {"Ascend310B1", "Ascend310B"},
        {"Ascend310B2", "Ascend310B"},
        {"Ascend310B3", "Ascend310B"},
        {"Ascend310B4", "Ascend310B"},
        {"Ascend910_957b", "Ascend910_95"},
        {"Ascend910_950z", "Ascend910_95"},
        {"Ascend910_958b", "Ascend910_95"},
        {"Ascend910_958a", "Ascend910_95"},
        {"Ascend910_9599", "Ascend910_95"},
        {"Ascend910_957d", "Ascend910_95"},
        {"Ascend910_9581", "Ascend910_95"},
        {"Ascend910_9589", "Ascend910_95"},
        {"MC62CM12AA", "MC62CM12A"}
    };
    const auto &iter = convertMap.find(socVersionStr);
    if (iter != convertMap.end()) {
        shortSocVersion = iter->second;
        return true;
    }
    PF_LOGE("get platform failed, convertMap does not find short soc %s version", socVersionStr);
    return false;
}
} // namespace
} // namespace platform_ascendc
```

**接口设计**

| 组件 | 模块名 | 接口名 | 接口含义 |
| --- | --- | --- | --- |
| RTS | rtGetNpuArch | aclrtGetNpuArch | 能够获取npu-arch/需要考虑兼容之前的版本 |
| FE | fe::PlatFormInfos | GetNpuArch | 支持npu arch的查询 |
| 算子 | tbe.common.platform.platform\_info | get\_npu\_arch | 支持npu arch的查询 |
| 产品线工具 | msopgen | -c compute unit | 计算 |
| 编译器 | bisheng | --npu-arch | |

#### 3.1.4.3 SF\_01\_068\_SR\_0002 GE/ACL领域实现设计

**现状与方案分析**

GE和ACL仓只依赖芯片短名（ShortSocVersion），用途也只有两个：

- 根据芯片形态，判断特性是否支持
- 根据芯片形态，获取特性的默认值

方案上可以考虑两种实现：

- 简单快速的方案是扩展"白名单"，但是对于未来新增芯片形态，需要不断追加，不方便维护。
- 另外一种方案是将特性和芯片形态收编到配置文件，**底层组件**提供接口。此处配置文件的功能类似platform组件已有字段`SoftwareSpec`，后续扩展只需要更新配置文件。例如，查询jit\_compile默认值字段：

```ini
[SoftwareSpec]
jit_compile_default_value=1
```

GE & ACL一共存在6处依赖，如下：

| 文件名 | 用途 | 负责人 | 是否可解耦 |
| --- | --- | --- | --- |
| main\_impl.cc | caffe转模型不支持部分芯片形态，有白名单，会报错"Invalid\_Argument(E10001): Value [0] for parameter [--framework] is invalid. Reason: Caffe is not supported in the current soc version" | 王宇晨 | DTS2023021606508，71及之后的芯片有些caffe算子不支持。1、可以去除依赖，转化时框架侧不拦截；2、在资料中补充可能的报错；3、caffe业界用的不多了，没看护 |
| davinci\_model.cc | 静态地址刷新依赖打包UpdateModelParam\_ascend910\_93.o，david预计未来也会支持此特性。 | 王宇晨 | 可以，注册字段区分版本。A2、A3当前编译产物没有差别，可以考虑解耦。runtime包，无兼容性问题。 |
| op\_compiler.cpp | 根据芯片形态获取jit\_compile默认值 | 王宇晨 | 已解耦。现有字段jit\_compile\_default\_value |
| swFeatureList.json | 软件特性兼容性判断接口依赖芯片形态，需要增加新名称 | 王宇晨 | 可以，芯片规格能力类配置，新增BF16和IF\_NAN字段 |
| rank\_table\_generator.cc | llm datadist根据芯片形态生成rank\_table配置 | 赵智慧 | 依赖hccl解决配置文件差异 |
| ascir\_builtin\_ops.cpp & platformv2.cpp | 自动融合特性区分芯片形态，需要增加新名称 | 储星 | 使用platform现有字段或npu-arch解耦 |

**llm datadist**

当前使用soc version判断芯片信号，由于hccl建链的约束，不同芯片使用不同格式的ranktable；llm datadist对用户屏蔽ranktable信息，由内部自动生成。

**整改方案：**

可将特性和芯片形态收编到配置文件，**底层组件**提供接口。此处使用配置文件的功能类似platform组件已有字段`SoftwareSpec`，后续扩展只需要更新配置文件。例如，查询ranktable\_version默认值字段：

```ini
[SoftwareSpec]
ranktable_version=1.0
```

#### 3.1.4.4 SF\_01\_068\_SR\_0002 HCCL领域实现设计

##### 3.1.4.4.1 背景&设计目标

存量代码中，针对不同的芯片的能力、topo、特性支持情况的不同，导致使用芯片类型区分走不同的代码分支，并且涉及的流程较多。后续如果芯片需要改名，对于开发、测试会带来很大工作量。

芯片类型变更的场景：

1. 新增场景：soc\_version名称规则不变，但增加了新的BIN的支持；比如当前DV100商用仅支持Ascend950PR\_9579和Ascend950PR\_957c，但未来可能会因为增加新的产品形态等原因，新增Ascend950PR\_957b；
2. 变更场景：soc\_version名称规则发生变更，比如DV100原名称为Ascend910\_9579，在2025 HC大会后修改为了Ascend950PR\_9579；根据A2/A3的经验，后续仍然可能发生类似变更；
3. 新代纪场景：新代纪芯片场景，比如增加Ascend960/Ascend970（DV121/DV200）。

痛点：

1. 在新增/修改soc\_version时，需要几乎所有领域配套修改，联调工作量巨大；
2. 部分领域（如算子）在修改时，修改点多、修改量大；

设计目标：

1. 新增场景，集合通信领域除了设备能力、ranktable、特性支持等模块做必要的修改，其他模块不修改，如必需要修改的要评审；
2. 变更场景，集合通信领域除了设备能力、ranktable、特性支持等模块做必要的修改，其他模块不修改，如必需要修改的要评审；

##### 3.1.4.4.2 现状

当前A2/A3/A5都有使用socVersion区分代码流程，主要呈现在三大方面：芯片能力、topo、特性支持等。

**1、A5使用socVersion代码情况：**

| socVersion使用 | 分类 |
| --- | --- |
| CommunicatorImplLite::UnfoldOp | 区分A5/A2走不同的execute |
| HcclSnapshotGetBufSize | 快照能力；非A5不支持（特性支持） |
| CastAlgoTypeVec | 根据芯片类型确定不同平面的算法 |
| CheckExecTimeOut | 算子执行超时时间；不同芯片类型支持能力不同（芯片能力？Task超时？） |
| IsEnableCounterNotifyByDevType | counter notify能力，不同芯片支持情况不同（芯片能力） |
| TopoMatchConcurrMesh::MatchTopo | topo过滤 |
| TopoMatchMeshNHR::MatchTopo | |
| TopoMatchMeshRing::MatchTopo | |
| TopoMatchMesh::MatchTopo | |
| TopoMatchNHR::MatchTopo | |
| TopoMatchPartialMesh::MatchTopo | |
| DevCapability::Init：已有获取芯片不同能力接口，不过当前也是写死的（Load910ACap / Load910A3Cap / LoadV82Cap） | |
| - isSupportWriteWithNotify | 芯片能力 |
| - isSupportStarsPollNetCq | 芯片能力 |
| - sdmaSendMaxSize | 芯片能力 |
| - rdmaSendMaxSize | 芯片能力 |
| - inlineReduceDataTypeMap | 芯片能力 |
| - inlineReduceOpMap | 芯片能力 |
| - sdmaInlineReduceAlignBytes | 芯片能力 |
| - notifySize | 芯片能力 |
| - isSupportDevNetInlineReduce | 芯片能力 |
| HrtGetDevicePhyIdByIndex | 应该不需要，直接用rt接口 |
| HrtIpcSetNotifyName | A5不需要ipc key的步骤（SDMA使用步骤不同） |
| NotifyFixedValue::NotifyFixedValue | 不同芯片，notify size不同（芯片能力） |
| DevRdmaConnection::DevRdmaConnection | 不同芯片支持的rdma qp模式不同（芯片能力） |

**A2/A3使用socVersion代码情况：**

| socVersion使用 | 分类 |
| --- | --- |
| CommBase::GetSocketsPerLink / CommRing::GetSocketsPerLink | 多QP特性（芯片能力（支持roce）&特性支持） |
| CommBase::SetTransportType | 根据芯片类型和topo相关信息区分建链类型（芯片链路&协议能力） |
| CommBase::GetRankLinkInfo / TransportManager::CreateDestSockets / HcclCommunicator::InitPreResource | 判断使用P2P时，enable P2P（芯片链路&协议能力） |
| CommBase::IsSupportInterHccs | |
| CommFactory::CheckCommPara | 有些芯片上未实现某些算法（算法特性） |
| CommP2P::CalcLink | 判断是否支持P2P协议（芯片链路&协议能力） |
| CommStar::SetTransportParam / TransportDirectNpu::GetQpMode | 不同芯片支持的rdma qp模式不同（芯片能力） |
| TopoInfoExtractor::CheckInitInfo | 根据芯片类型判断topo类型（Topo描述） |
| TopoInfoExtractor::SetTopoInfoForLevel1 | 根据芯片类型判断topo类型分平面（Topo描述） |
| TopoInfoExtractor::IsDiffDeviceModuleInServer | 用来标识集群中是否存在910B A+X形态（Topo描述） |
| TopoInfoExtractor::SetAHCSubGroupsAndAlgOption / TopoInfoExtractor::AHCCommSubgroupInit | 不同芯片根据topo实现不同算法类型（Topo描述&特性能力） |
| CollAllGatherCommExecutor::CalcCombinedCommInfo / CollAllGatherCommExecutor::KernelRun / CollScatterCommExecutor::KernelRun | 根据芯片类型判断topo类型分平面（Topo描述） |
| CollAllGatherCommExecutor::KernelRun / CollAllReduceCommExecutor::KernelRun | 算法步骤变化 |
| CollAllGatherCommExecutor::Getlevel1CommRank | 根据芯片类型判断topo类型分平面（Topo描述） |
| CollAllGatherMeshAivExecutor::CalBlockDim / CollAllGatherMeshAivFor91093Executor::CalBlockDim / CollAllGatherMeshAivSmallCountExecutor::CalBlockDim / CollAllReduceMeshAivExecutor::CalBlockDim / CollAlltoAllMeshAivExecutor::CalBlockDim / CollAlltoAllMeshAivSmallCountExecutor::CalBlockDim / CollReduceScatterMeshAivExecutor::CalBlockDim / CollReduceScatterMeshAivFor91093Executor::CalBlockDim / CollReduceScatterMeshAivSmallCountExecutor::CalBlockDim | 不同芯片类型block dim数量不同（芯片能力） |
| CollAllGatherMeshExecutor::CalcLevel0CommInfo / CollAllGatherMeshGraphExecutor::CalcLevel0CommInfo / CollAllGatherMixExecutor::CalcLevel0CommInfo / CollAllGatherSmallCountExecutor::CalcCombinedCommInfo / CollAllGatherVMeshExecutor::CalcLevel0CommInfo / CollAllReduceCommExecutor::CalcCombinedCommInfo / CollAllReduceCommExecutor::KernelRun / CollAllReduceMixExecutor::CalcLevel0CommInfo / CollRunAlltoAllVTwoLevelPipeline::CalNoScratchAlltoallCommInfo / CollBroadcastCommExecutor::CalcCombinedCommInfo / CollBroadcastCommExecutor::KernelRun / CollBroadCastMix::CalcLevel0CommInfo / CollReduceCommExecutor::CalcCombinedCommInfo / CollReduceScatterMixExecutor::CalcLevel0CommInfo / CollScatterCommExecutor::CalcCombinedCommInfo / CollCommExecutor::PrepareLevel1CommInfo / hcclImpl::PrepareLevel1CommInfo | 根据芯片类型判断topo类型分平面（Topo描述） |
| CollAllGatherMeshExecutor::KernelRun / CollAllGatherMeshGraphExecutor::KernelRun | 根据芯片类型选择不同topo算法（Topo描述&特性能力） |
| CollAllGatherMeshOpbaseExecutor::IsSmallData / CollAllReduceExecutor::IsAllReduceSmallData | 算法步骤变化 |
| CollAllGatherMixExecutor::CalcStreamNum | 根据芯片类型选择不同topo算法（Topo描述&特性能力） |
| CollAllGatherMixExecutor::KernelRun | 根据芯片类型选择不同topo算法（Topo描述&特性能力） |
| CollAllReduceExecutor::GetSliceNum | 根据芯片类型选择不同topo，计算不同资源（Topo描述） |
| CollAllReduceMeshExecutor::ParseParam / CollAllReduceMixExecutor::ParseParam / CollReduceMeshExecutor::ParseParam / CollReduceScatterMeshExecutor::ParseParam / CollReduceScatterMeshGraphExecutor::ParseParam / CollReduceScatterVMeshExecutor::ParseParam | 根据芯片类型判断topo类型分平面（Topo描述） |
| CollAllReduceMeshExecutor::KernelRun / CollAllReduceMeshSmallCountExecutor::KernelRun / CollAllReduceMixExecutor::KernelRun / CollAlltoAllMeshAivExecutor::KernelRun / CollBroadcastMeshExecutor::KernelRun / CollBroadCastMix::KernelRun / CollReduceMeshExecutor::KernelRun / CollReduceScatterMeshDmaEliminationExecutor::KernelRun / CollReduceScatterMeshExecutor::KernelRun / CollReduceScatterMeshGraphExecutor::KernelRun / CollReduceScatterMixExecutor::KernelRun / CollReceiveExecutor::RunLoop | 根据芯片类型选择不同算法（Topo描述&特性能力） |
| CollAllReduceMeshSmallCountExecutor::CalcScratchMemFlag / CalcScratchMemSize / CollAllReduceMixExecutor::CalcStreamNum / CollAllReduceRingExecutor::CalcStreamNum / CollRunAlltoAllVTwoLevelPipeline::CalcScratchMemSize / CollBroadcastMeshExecutor::CalcStreamNum / CollBroadCastMix::CalcStreamNum / CollBroadcastRingExecutor::CalcStreamNum / CollReduceScatterMixExecutor::CalcStreamNum / hcclImpl::InitMultiStreamResource | 根据芯片类型选择不同topo，计算不同资源（Topo描述） |
| CollAllReduceMixExecutor::CollAllReduceMixExecutor / CollAllReduceRingExecutor / CollBroadCastMix / CollBroadcastRingExecutor / CollReduceScatterMixExecutor / CollReduceScatterRingExecutor | 算法步骤变化 |
| CollRunAlltoAllVTwoLevelPipeline::GetOpMeta | 算法步骤变化 |
| CollRunAlltoAllVTwoLevelPipeline::KernelRun / CollBroadcastCommExecutor::KernelRun / CollBroadcastExecutor::RunLoopInner / CollBroadcastExecutor::IsBroadcastSmallData / CollReduceScatterCommExecutor::IsSmallData / CollReduceScatterCommExecutor::KernelRun / CollReduceScatterDeterExecutor::CalcLoopMaxCount / CollReduceScatterDeterExecutor::IsSmallData / CollScatterExecutor::KernelRunLevel1 | 算法步骤变化 |
| CollRunAlltoAllDirectFullmesh::GetLocalSDMAGroupInfo / CollRunAlltoAllDirectFullmesh::KernelRun / CollReduceCommExecutor::KernelRun / CollReduceScatterDeterExecutor::KernelRun | 根据芯片类型区分不同topo（Topo描述） |
| CollReduceScatterRingExecutor::ParseParam | 算法步骤变化 |
| AllGatherOperator::SelectAlg / AllGatherVOperator::SelectAlg / AllReduceOperator::SelectAlg / AlltoAllOperator::SelectAlgforAiv / AlltoAllOperator::SelectAlgforAlltoAll / BroadCastOperator::SelectAlg / CollAlgOperator::SelectAlgforAHC / ReduceOperator::SelectAlg / ReduceScatterOperator::SelectAlg / ReduceScatterVOperator::SelectAlg / ScatterOperator::SelectAlg | 不同芯片不同算法选择（特性功能） |
| AlltoAllOperator::PreparePreOpParam | 是否支持aicpu能力（特性功能） |
| AlltoAllOperator::IsSatisfyAlltoallPipelineCondition / AlltoAllOperator::IsSatisfy91093OffloadCondition / AlltoAllOperator::IsSatisfyAlltoAllAivCondition / CollAlgOperator::IsMultiMeshInlineReduce / SatisfyIntraSuperPod / FullmeshPairwiseSatisfyHighPerfAlltoallMeshCondition | 算法步骤变化 |
| CollAlgOperator::Is2U2PInfer / CollAlgOperator::Is910BSingleMesh | 根据芯片类型区分不同topo（Topo描述） |
| AlgConfigurator::SelectCurrOpAlgType / AlgConfigurator::SetAlgoLevel1 / AlgConfigurator::GetDefaultAlgoLevel1V1 / AlgConfigurator::GetDefaultAlgoLevel0StandardCard / AlgConfigurator::GetDefaultAlgoLevel0Module | 根据芯片类型区分不同topo算法（Topo描述） |
| AlgConfigurator::SupportDeterministicOptim | 确定性计算算法（特性功能） |
| IsSupportDirectFullmeshForAlltoallv | 不同芯片不同算法选择（特性功能） |
| Is310P3Common / HcclCommunicatorAttrs::Is310P3Common | |
| CalculatePiplineSliceNum | pipeline算法（特性功能） |
| GetAivOpBinaryPath | 支持aiv场景（特性功能） |
| Barrier / ClearAivSyncBuf | |
| ExecuteKernelLaunchInner / ExecuteKernelLaunch | 根据芯片类型区分不同topo（Topo描述） |
| DetectConnectionAnomalies::AddIpQueue | 310P等芯片不支持该维测功能（特性功能） |
| Heartbeat::RegisterToHeartBeat / Heartbeat::UnRegisterToHeartBeat | 310P等芯片不支持该维测功能（特性功能） |
| Heartbeat::GetSamePlaneConnInfo | 根据topo确定vnic还是nic（topo描述&芯片能力） |
| Heartbeat::GetConnectRank | 根据芯片类型区分不同topo（Topo描述） |
| ParseHostSocketPortRange / ParseNpuSocketPortRange | 310P等芯片不支持socket端口功能（特性功能） |
| CheckOneSidedBackupAndSetDevId / HcclCommunicator::CheckOneSidedBackupAndSetDevId | 支持备卡（芯片能力&特性功能） |
| OpExeCounter::InitCounter | 310P等芯片不支持该维测功能（特性功能） |
| TopoInfoDetect::GenerateLocalRankInfo / TopoInfoExchangeAgent::ConstructRankTableServerId | 获取超节点id |
| TopoInfoDetect::Struct2JsonRankTable / TopoinfoRanktablePartition::Struct2JsonRankTable | ranktable版本号（特性功能） |
| TopoInfoExchangeAgent::VerifyClusterBackupDeviceIP / HcclCommunicator::IsEnableBackupLink | 重执行特性支持（特性功能） |
| TopoInfoExchangeAgent::VerifyClusterSuperPodInfo | 超节点模式下, 校验superPodId和sdid值有效 |
| TopoInfoParse::CheckServerInnerRankInfo | topo相关（Topo描述） |
| TopoInfoParse::IsAllRankSamePlane | 根据芯片类型区分不同topo（Topo描述） |
| TopoinfoRanktableConcise::GetSingleDevice | device id不同芯片有不同规格（芯片能力） |
| TopoinfoRanktableConcise::GetSingleDeviceIp | |
| TopoinfoRanktableConcise::GetSingleBackupDeviceIp / TopoinfoRanktableConcise::VerifyBackupDeviceIpAndPort | 备卡特性（芯片能力&特性功能） |
| TopoinfoRanktableStandard::GetHcomInfo | |
| TopoinfoRanktableStandard::GetLabSingleGroup / TopoinfoRanktableStandard::GetDevList / CheckDeviceNumValid | 设备数量（芯片能力） |
| SetRetryEnable | 重执行特性支持（芯片能力&特性功能） |
| HcomCheckReduceDataType / HcclCommunicator::CheckReduceDataType | reduce类型支持情况（芯片能力&特性功能） |
| IsSupportHCCLV2 | david支持 |
| ZeroCopyAclGraph::SetAclGraphZeroCopyMode | acl graph支持（芯片能力&特性功能） |
| HcclOneSidedService::IsUsedRdma | 是否支持rdma（芯片能力） |
| HcclOneSidedService::InitAicpuUnfoldMode | aicpu支持（特性功能） |
| TransportManager::Alloc | 分级建链，优化建链性能（特性功能） |
| TransportManager::CreateLink | capture特性 |
| TransportManager::GetTransportType | 选择不同协议类型（芯片能力） |
| HcclCommunicatorAttrs::CheckDeviceType | |
| HcclCommunicatorAttrs::SetInnerServerAverageDevice / GetModuleIdx / IsDiffDeviceModule | 根据芯片类型区分不同topo（Topo描述） |
| HcclCommunicatorAttrs::InitHccsPortNum / hrtGetHccsPortNum | hccs port数量（芯片能力） |
| HcclCommunicatorAttrs::SetRankInfoList / CheckRankTable | 校验device id范围（芯片能力） |
| HcclCommunicatorAttrs::CalAndSetMeshAggRankSize | topo ranksize等（Topo描述） |
| HcclCommunicatorAttrs::IsSupportEnableRoce | roce能力（芯片能力） |
| HcclCommunicator::Init | 加载aiv二进制（特性能力） |
| HcclCommunicator::IsSupportZeroCopy | 零拷贝能力（芯片能力&特性功能） |
| HcclCommunicator::GetWorkspaceSubStreamNum | 根据芯片区分topo，计算资源（Topo描述） |
| HcclCommunicator::HcclSelectAlg | superkernel只支持A3单机（特性能力） |
| HcclCommunicator::CheckDeviceType | 设备类型范围 |
| HcclCommunicator::RegisterRanksToDca / AddOpInfoToHeartBeat / DeleteOpInfoToHeartBeat / RegisterToHeartBeat | 某些芯片不支持维测特性（特性能力） |
| HcclCommunicator::AllGather / AllGatherV / AllGatherOutPlace / AllGatherVOutPlace / AllReduce / AllReduceOutPlace / AlltoAllV / AlltoAllVOutPlace / AlltoAllVC / AlltoAllVCOutPlace / AlltoAll / Broadcast / BroadcastOutPlace / Scatter / ScatterOutPlace / Reduce / ReduceOutPlace / ReduceScatter / ReduceScatterOutPlace / ReduceScatterV / ReduceScatterVOutPlace / BatchSendRecv / Send / SendOutPlace / Receive / ReceiveOutPlace | aicpu支持（特性功能） |
| HcclCommunicator::ExecOpAlltoAll / NslbDp\_CollectOperTable / NslbDp\_CollectSendAdjTable | 芯片区分topo，选择不同算法（Topo描述） |
| HcclCommunicator::CaptureSlaveStreams | capture能力支持（芯片能力&特性功能） |
| HcclCommunicator::BuildOpRemoteResParam / hrtGetNotifySize / TransportHeterogRoce::GetNotifySize / TransportRoceMem::GetNotifySize | notifysize（芯片能力） |
| HcclCommunicator::CreateCommResource | MC2支持场景（特性功能） |
| HcclCommunicator::CreateCommAndStreamRes | 芯片区分topo，选择不同算法（Topo描述） |
| HcclCommunicator::GetTopoDesc | 芯片区分topo，选择不同算法（Topo描述） |
| HcclCommunicator::SetMemoryRange | 零拷贝能力（芯片能力&特性功能） |
| HcclCommunicator::RegisterCommUserMem / DeregisterCommUserMem / ExchangeCommUserMem | |
| HcclCommunicator::GetNetLayers / GetInstTopoTypeByNetLayer | 芯片区分topo（Topo描述） |
| HcclCommunicator::InitDispatcher / DispatcherCtx::Init | ffts+能力支持（芯片能力&特性功能） |
| HcclCommunicator::InitHDCommunicate / UnRegisterBackGroundThread | aicpu HDC能力（特性功能） |
| HcclCommunicator::DestroyAicpuComm | aicpu支持（特性功能） |
| CommConfig::SetConfigDeterministic / ParseDeterministic | 确定性能力（特性功能） |
| AicpuDispatcher::SignalWaitWithNotify / GetNotifyType | 310P场景用event，其他用notify（芯片能力？） |
| AicpuDispatcher::LaunchTask | 异常cq处理，310P不支持？（芯片能力？） |
| TaskOrchestrator::OverflowAddrCheck | 地址溢出能力（芯片能力） |
| TaskOrchestrator::RunConcreteAlgorithm | |
| AicpuKfcBatchwriteProcess::RunSlaveRpcServerForApi / AicpuKfcProcess::RunRpcServerApi / RunKernelAicpuServerForTilingApi / HcclAllocComResourceByTiling / HcclCreateComResourceByComm | aicpu V1版本，不支持新芯片（特性功能） |
| InitSqCqFun / DispatcherAiCpu::Init | 不同芯片sqe格式不同（芯片能力） |
| InitChipType | |
| GetCcOpType | |
| SetAlgoLevel1 | 芯片区分topo，选择不同算法（Topo描述） |
| PrepareHcommInstance | |
| AicpuKfcProcess::AicpuCcOpExe | |
| AicpuRunRpcServer | |
| RunAicpuRpcSrvLaunch | |
| HcclCommAicpu::InitTopoInfo | |
| AicpuHcclProcess::CallMC2MaintenanceThread | 后台线程（特性功能） |
| HcclOneSideServiceAicpu::Init | 单边通信aicpu只支持A3（特性功能） |
| HcomRegRemoteAccessMem | |
| GetRankList | |
| HcomNormalInit | 310P异构场景（特性功能） |
| InitCommRootInfo / HcclBroadcast / HcclScatter / HcclReduce | nslb |
| HcclSetConfig | 确定性（特性功能） |
| HcclGetOpBasedMemSize | |
| HrtRaSendWrlistExt | 910A和910B的hccp接口不同 |
| hrtRaGetDeviceAllNicIP | nic数量（芯片能力） |
| hrtMalloc / Malloc | 不同芯片参数不同（芯片能力&特性功能） |
| hrtGetPairDevicePhyId | |
| P2PMgmt::CheckMarsterId | |
| P2PMgmt::IsNeedEstablishP2Pconnection | |
| P2PMgmt::IsStandardCardFor910B | 区分卡类型 |
| device\_capacity.cc | 提取能力（芯片能力） |
| GetMaxDevNum | 机内多少个卡 |
| IsSuperPodMode | 是否可以不区分芯片，通过hrtGetDeviceInfo来确认 |
| GetBandWidthPerNPU | 不同芯片获取带宽能力（HCCS/PCIE/RDMA）（芯片能力） |
| IsDataTypeSupport / IsRedOpSupport | 支持reduce的op和datatype（芯片能力） |
| SetHccLExecTimeOut / DispatcherPub::GetNotifyMaxWaitTime | 算子执行时间（芯片能力） |
| ParseRDMATimeOut | rdma超时时间（芯片能力） |
| ParseOpExpansion | 不同芯片支持不同加载模式（特性功能） |
| MrManager::MapMem / MemMappingManager::MapMem / MemMappingManager::ReleaseDevVA | |
| GetRdmaDoorbellAddr / CalcDbAddr | DB地址不同（芯片能力） |
| TbeCrackCleard::CrackInit / TbeVectorReduce::Init | |
| TbeCrackCleard::Run | 只支持部分芯片（特性能力） |
| TbeCrackCleard::GetopInfoIndex / TbeVectorReduce::GetOpInfoIndex | |
| TbeVectorReduce::LoadOpBinary | acl magic不同（芯片能力？） |
| TbeVectorReduce::IsSupportOperatorOverflowDevType910A | 地址溢出能力（芯片能力） |
| TbeVectorReduce::IsSupportOperatorDevType910A | |
| TbeVectorReduce::GetKernelName | |
| TbeVectorReduce::GetCoreNum | 核数（芯片能力） |
| TransportDirectNpu::IsUseQpCreateWithAttrs | 区分QP接口（特性功能） |
| TransportDirectNpu::CreateOneQp | QP深度（特性功能） |
| TransportDirectNpu::CreateSingleQp | socket数量（特性功能） |
| TransportIbverbs::IsSupportTransportWithReduce | rdma reduce能力（芯片能力） |
| TransportIbverbs::IsTemplateMode | 模板支持qp回绕（特性功能） |
| TransportRoceMem::CheckRdmaVal | 校验sl范围（芯片能力） |
| TransportBase::ExchangeTgidMesg | 交换信息不同（特性功能） |

##### 3.1.4.4.3 优化设计

整体分为三大类：芯片能力、拓扑、特性支持，基于这三大类进行功能抽象，抽象三个模块用于提供能力供业务使用，其他业务代码则不再依赖socVersion。

**【芯片能力】dev\_capability.cc**

1、提供初始化接口，内部完成能力、配置等信息获取：

```cpp
void HcclDevCapInit(uint32_t deviceId)
```

2、提供获取接口，例如：

```cpp
uint32_t GetNotifySize(uint32_t deviceId)
```

**【拓扑】**

1. 继承rankGraph设计实现，rankGraph主要用ranktable、topo表生成，代码处理不需要感知芯片类型
2. ranktable自动生成场景，需要感知芯片支持类型

**【特性支持】**

1. 这些功能主要由于交付节奏、版本规划等原因仅支持部分芯片；
2. 收拢到一个功能模块（特性支持模块）中，提供接口查询支持情况。
3. Feature支持情况初始化时，内部需感知芯片（按交付节奏决定）

例如：`GetSupportFeature(deviceId, Feature);` 仅接口内部获取socVersion，降低socVersion的滥用

```cpp
enum Feature {
    AICPU_EXPANSON,
    FFTSxxx,
    OP_RETRY,
    ....
}
```

**SocVersion分类汇总**
这里是思维导图，可以查看原始设计文档。

| 分类 | 数量 | 说明 |
| --- | --- | --- |
| 芯片能力 | 70+ | NPU能力：支持reduce的OP和dataType、HCCS最大带宽、PCIE最大带宽、notify寄存器大小、sqe格式不同；host控制面流程上从platform取调度架构；RoCE网卡：QP支持模式、是否支持备卡、最大带宽、是否支持write with reduce；UB网卡：CCU架构 |
| 拓扑 | 90+ | 根据不同类型、链接关系等选择不同的算法；平面拓扑类型、链接关系、平面大小等；不同机型的NPU最大数量（机型相关的由hccl自行维护） |
| 特性支持情况 | 100+ | 部分算法只支持较新的芯片：aicpu场景（A2不支持）、FFTS+（仅A2支持）、多QP功能、重执行功能、链接异常探测/心跳等运维、superkernel、capture功能等 |
| 文件名&二进制带socVersion | | 例如910\_93, 910\_95 |

处理方式：

- 芯片能力 → 能力模块中增加对应字段
- 拓扑 → 通过ranktable&拓扑文件获取？自动生成ranktable场景可能还需要感知socVersion，但也只在生成ranktable中感知
- 特性支持 → 收敛到一个功能模块（特性支持模块）中，提供接口查询支持情况。例如：`GetSupportFeature(deviceId, Feature);` 仅接口内部获取socVersion，降低socVersion的滥用
- 文件名&二进制 → 需修改为不带socVersion，通过支持情况选择算法文件

```cpp
enum Feature {
    AICPU_EXPANSION,
    FFTSxxx,
    OP_RETRY,
    ...
}
```

#### 3.1.4.5 SF\_01\_068\_SR\_0002 Runtime领域实现设计

##### 3.1.4.5.1 现状

当前Runtime对外提供了芯片规格的查询能力接口，例如`rtsDeviceGetInfo`，可以获取芯片的核数、内存大小、L2等信息。

但是在未插卡场景，也就是离线场景下，由于Runtime无法调用驱动接口获取到NPU型号和实际真实的芯片规格，所以Runtime又对外提供了`rtSetSocVersion`接口让用户指定当前进程所使用的芯片型号。

用户在离线场景下进行算子/图的编译，编译的过程中会调用Runtime的芯片规格查询能力接口获取之前set的芯片型号对应的相关规格。该流程中，~~当前Runtime是在MacroInit和config中硬编码了每一款芯片的主要规格，要新增或修改规格，需要修改业务代码，非常不灵活。~~ **（已重构）** 重构后 Runtime 采用三层初始化：`config/*/dev_info_reg.cc` 编译期注册默认值 → `ParseIniFile()` 运行时读取 ini → `devPropsUpdateFunc()` 可选的运行时动态调整。

**重构前**（已删除）：
```cpp
// 旧代码，已由 UpdateDevProperties() 替代
void Runtime::MacroInit(const rtChipType_t chipTypeVal)
{
    macroValue_.rtsqDepth = 4096U;
    switch (chipTypeValue) {
        case CHIP_MINI:
            MacroInitMini();
            break;
        case CHIP_CLOUD:
            MacroInitCloud();
            break;
        case CHIP_CLOUD_V2:
            MacroInitCloudV2();
            break;
    }
}

// 重构后（core/src/runtime.cc L302-L342）：
void Runtime::UpdateDevProperties(const rtChipType_t chipTypeValue, const std::string& socVersion)
{
    RtIniAttributes iniAttrs = {};                             // 局部变量（非成员变量）
    ParseIniFile(socVersion, iniAttrs);                        // 统一读 ini（入参为 socVersion 字符串）
    UpdateDevPropertiesFromIniAttrs(chipTypeValue, iniAttrs);   // CompareAndUpdate 更新 DevProperties
    // 仅 910_B_93 有 devPropsUpdateFunc（动态调整 baseAicpuStreamId）
    DevDynInfoProcFunc func{};
    if ((GET_DEV_INFO_PROC_FUNC(chipTypeValue, func) == RT_ERROR_NONE) && (func.devPropsUpdateFunc != nullptr)) {
        DevProperties props;
        GET_DEV_PROPERTIES(chipTypeValue, props);
        func.devPropsUpdateFunc(props);
        SET_DEV_PROPERTIES(chipTypeValue, props);
    }
    DevProperties finalProps;
    if (GET_DEV_PROPERTIES(chipTypeValue, finalProps) == RT_ERROR_NONE) {
        starsPendingMax_ = finalProps.rtsqDepth * 3U / 4U;

        // 刷新 Runtime 缓存
        propertiesMap_[chipTypeValue] = finalProps;
        if (chipTypeValue == GetChipType()) {
            curChipProperties_ = finalProps;
        }
        // 刷新 NpuDriver 缓存（仅在已构造时）
        Driver* const npuDrv = driverFactory_.GetDriverIfCreated(NPU_DRIVER);
        if (npuDrv != nullptr) {
            npuDrv->RefreshDevProperties(finalProps);
        }
        // 刷新已有 RawDevice 缓存（仅匹配 chipType）
        for (uint32_t i = 0U; i <= RT_MAX_DEV_NUM; i++) {
            for (uint32_t j = 0U; j < tsNum_; j++) {
                Device* const dev = devices_[i][j].GetVal();
                if ((dev != nullptr) && (dev->GetChipType() == chipTypeValue)) {
                    dev->RefreshDevProperties(finalProps);
                }
            }
        }
    }
}

// 旧代码，Config::InitHardwareInfo 已通过 dev_info_reg.cc 静态注册替代
rtError_t Config::InitHardwareInfo() const
{
    InitHardwareInfoMiniV1();
    InitHardwareInfoCloudV1();
    ...
}
```

实际上，CANN 已有 platformInfo 模块提供了芯片的规格定义，采用的是 ini 方式维护。**重构后**，每新增一款芯片只需在 `config/` 目录下创建 `dev_info_reg.cc` 注册 DevProperties 默认值，并在对应的 `Ascendxxx.ini` 中配置流参数即可，无需修改业务代码。

```
runtime
└── platform
    └── platform_config
        ├── Ascend910_9582.ini
        ├── Ascend910_9584.ini
        ├── Ascend910_9587.ini
        ├── Ascend910_9588.ini
        ├── Ascend910_9589.ini
        ├── Ascend910_9591.ini
        ├── Ascend910_9592.ini
        ├── Ascend910_9599.ini
        ├── Ascend910A.ini
        ├── Ascend910B.ini
        ├── Ascend910B1.ini
        ├── Ascend910B2.ini
        ├── Ascend910B2C.ini
        ├── Ascend910B3.ini
        ├── Ascend910B4-1.ini
        └── Ascend910B4.ini
```

开源开放后，platformInfo和Runtime同属3.1包，因此可以做到芯片规格的定义同源，统一从platformInfo中出NPU相关的规格，包括调度相关的规格，避免规格存在差异。

此外，当前Runtime代码中存在chipType、socType、archType、platformConfig、archVersion等含义混淆或重复的芯片名称相关概念，也需要一并厘清和收编。

##### 3.1.4.5.2 优化设计

**重构前**：Runtime 的 MacroInit 中仅 MDC（adc）和 610_lite 平台支持从 platformInfo 获取规格，其余平台全部硬编码。

**重构后**（已实现）：所有平台统一通过 `ParseIniFile()` 读取 ini 配置，实现位于 `core/src/device/ini_parse_utils.cc`：

```cpp
// 当前实现（core/src/device/ini_parse_utils.cc）
void ParseIniFile(rtSocType_t socType, RtIniAttributes& iniAttrs)
{
    const std::string socVersion = GetSocVersionStrByType(socType);
    if (socVersion.empty()) { return; }
    if (fe::PlatformInfoManager::Instance().InitializePlatformInfo() != 0U) { return; }
    fe::OptionalInfos optInfos;
    fe::PlatFormInfos platInfos;
    if (fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, platInfos, optInfos) != 0U) { return; }
    InitStreamInfo(iniAttrs, &platInfos);  // 读取 4 个 ini 字段
}
```

在线场景：setdevice 的时候，才知道芯片型号；离线场景：setsocversion 的时候才读出来。两种场景均调用 `UpdateDevProperties(chipType, socVersion)`。

涉及到的芯片调度规格有（**注意：以下为重构前的旧结构体，已被 `RtIniAttributes` + `DevProperties` 替代**）：

```cpp
// ===== 旧代码（已删除）=====
struct RtMacroValue {
    uint32_t maxPersistTaskNum;      // 仅老芯片判断是否回CQE，似乎没有存在的必要。只有1951 DC用，单独列出去。使用点：IsPersistentTaskFull，只有老形态在用。Runtime启动后进程内总共申请的下沉流的TaskID有没有限制。Stream::GetTaskRevFlag调用了IsPersistentTaskFull。可以问下曾哥，看有没有存在的必要。
    uint32_t maxTaskNumPerStream;    // 告诉GE一条模型下沉流可以下发多少个SQE，相比rtsqDepth扣掉了几个SQE。GE已经不调用rts接口获取了，需要确认下。
    uint32_t maxSinkTaskNum;         // taskAlloc申请下沉task的taskInfo时判断使用，只要内存足够就不应该拦截用户想要下发的task总数。不应该拦截，删掉，规格应该填FFFF之类的。
    uint32_t maxSupportTaskNum;      // taskAlloc申请单算子task的taskInfo时判断使用，只要内存足够就不应该拦截用户想要下发的task总数。不应该拦截，删掉。璐瑶在串讲视频里面先保留。args loader里面有个最大限制，超过这个就不允许了。如果必须删除的话，就在判断里面（例如UmaArgLoader::Init里面的maxArgAllocator_ = new ...）设置个超大值。
    uint32_t pctraceFileLength;      // 原来来源于算子注册老接口的funcMode配置为pc trace，切换新算子接口后，该功能废弃，可以删除。删掉pctrace这两个字段和赋值的地方。在Context::LaunchKernel里面用到了ConfigPCTraceTask，结合注释just offline support pctrace，看下能不能删除。offline也就是RC场景。
    uint32_t pctraceFileHead;        // 原来来源于算子注册老接口的funcMode配置为pc trace，切换新算子接口后，该功能废弃，可以删除。删掉pctrace这两个字段和赋值的地方
    uint32_t maxAllocStreamNum;      // 保留，表示流的规格
    uint32_t stubStreamCount;        // 删除。stub相关字段为离线编译态的东西，GE已经不再使用
    uint32_t stubEventCount;         // 删除。stub相关字段为离线编译态的东西，GE已经不再使用
    uint32_t stubModelCount;         // 删除。stub相关字段为离线编译态的东西，GE已经不再使用
    uint32_t stubNotifyCount;        // 删除。stub相关字段为离线编译态的东西，GE已经不再使用
    uint32_t stubCntNotifyCount;     // 删除。stub相关字段为离线编译态的东西，GE已经不再使用
    int32_t maxReportTimeoutCnt;     // 打日志用的？意义不明。流同步的时候会调驱动接口，logicCqeReport。读不到cqe就记一次，超过一定次数会报超时的回调，该字段不是芯片规格，不应该放在这里。挪位置。71、81、等不用了，mdc还在用
    uint32_t maxTaskNumPerHugeStream; // 保留，huge stream相关字段，mdc已经在使用了
    uint32_t maxAllocHugeStreamNum;  // 保留，huge stream相关字段，mdc已经在使用了
    uint32_t stubCmoCount;           // 删除
    uint32_t maxModelNum;            // 外部无人使用，删除rtGetMaxModelNum接口。ge没人调用了，联系人：pei an
    uint32_t rtsqDepth; // 保留，这才是真正的深度字段
};
```

**重构后的结构体**（已实现，位于 `src/runtime/inc/device/dev_info.h`）：

```cpp
// ===== 当前代码 =====
// RtMacroValue 已重命名为 RtIniAttributes，仅保留 4 个从 ini 读取的字段
struct RtIniAttributes {
    uint32_t normalStreamNum = 0U;     // ini SoCInfo.normal_stream_num
    uint32_t normalStreamDepth = 0U;   // ini SoCInfo.normal_stream_depth
    uint32_t hugeStreamNum = 0U;       // ini SoCInfo.huge_stream_num
    uint32_t hugeStreamDepth = 0U;     // ini SoCInfo.huge_stream_depth
};

// DevDynInfoProcFunc 中的回调也已更新
using DEV_PROPS_UPDATE_FUNC = void (*)(DevProperties&);
struct DevDynInfoProcFunc {
    DEV_PROPS_UPDATE_FUNC devPropsUpdateFunc = nullptr;  // 原 macroInitFunc 已替换
};
```

**原 RtMacroValue 字段的去向**（已全部完成）：
- **迁移到 DevProperties（16 个）**：maxPersistTaskNum, maxSupportTaskNum, stubEventCount, maxReportTimeoutCnt, rtcqDepth, baseAicpuStreamId, expandStreamRsvTaskNum, expandStreamSqDepthAdapt, expandStreamAdditionalSqeNum, rsvAicpuStreamNum, maxPhysicalStreamNum, maxAllocStreamNum, rtsqDepth, maxTaskNumPerStream, maxTaskNumPerHugeStream, rtsqReservedTaskNum（新增）
- **直接删除（4 个）**：maxSinkTaskNum, pctraceFileLength, pctraceFileHead, maxModelNum

**初始化流程**（已实现）：
- 离线场景：`rtSetSocVersion` → `UpdateDevProperties(chipType, socVersion)` 从 ini 读取配置并更新 DevProperties
- 在线场景：`Runtime::Init()` → `UpdateDevProperties(chipType, socVersion)` 同样的流程
- DevProperties 按芯片类型隔离存储在 Map 中，支持多芯片并存场景

以上需要保留的调度规格，参考MDC芯片定义在芯片ini中：

```ini
[SoCInfo]
ai_core_cnt=4
cube_core_cnt=4
vector_core_cnt=4
ai_cpu_cnt=2
memory_type=0
memory_size=
l2_type=0
l2_size=16777216
l2PageNum=64
normal_stream_num=128
normal_stream_depth=4096
huge_stream_num=0
huge_stream_depth=8192
core_type_list=AICore,VectorCore
cube_vector_combine=fuse
```

**已实现的 ini → DevProperties 映射关系**（通过 `CompareAndUpdate` 比对更新）：

| ini 字段 (SoCInfo) | RtIniAttributes 字段 | 更新的 DevProperties 字段 |
|---------------------|---------------------|--------------------------|
| `normal_stream_num` | `normalStreamNum` | `maxAllocStreamNum` |
| `normal_stream_depth` | `normalStreamDepth` | `rtsqDepth`、`maxTaskNumPerStream`（部分平台需减去 rtsqReservedTaskNum） |
| `huge_stream_num` | `hugeStreamNum` | `maxAllocHugeStreamNum` |
| `huge_stream_depth` | `hugeStreamDepth` | `maxTaskNumPerHugeStream` |

- 如果ini中不存在想要读取的值，则视为该配置项为0，保留 DevProperties 中由 `dev_info_reg.cc` 注册的原值

涉及到的AICORE的规格，例如核数、L0、L2、速率、内存等，均可以在ini中找到对应的规格。

```cpp
struct HardWareConfig {
    uint32_t platformConfig;                 /* PlatformInfo */
    rtAiCoreSpec_t aiCoreSpec;               /* AiCoreSpec */
    rtAiCoreMemorySize_t aiCoreMemorySize;   /* AiCoreMemorySize */
    rtAiCoreMemoryRates_t aiCoreMemoryRates; /* AiCoreMemoryRates */
    rtMemoryConfig_t memoryConfig;           /* MemoryConfig */
};
```

其中以下接口已在 commit `7f5acca1`（2026-01-04）中完成删除：

- ~~`rtGetAiCoreMemoryRates`~~ ✅ 已删除
- ~~`rtSetAiCoreMemorySizes`~~ ✅ 已删除
- ~~`rtGetMemoryConfig`~~ ✅ 已删除
- ~~`rtGetAiCoreSpec`~~ ✅ 已删除
- ~~`rtAiCoreMemorySizes`~~ ✅ 已删除

此外，`rtGetMaxModelNum` 接口也已同步删除（`maxModelNum` 字段删除后 GE 无调用方）。


对于`rtGetAiCoreCount`和`rtGetAiCpuCount`这两个接口，之前Runtime在离线场景下返回不支持，现在也可以通过platformInfo获取对应的芯片的规格。
这两个接口能获取到核数信息后天然就支持了。

经过以上代码重构优化后，Runtime代码要能够做到内部仅维护一份当前芯片或device的规格，在setDevice或rtSetSocVersion时从platformInfo那获取并缓存到本地，对外提供的get函数直接本地缓存中返回对应的芯片规格。

下面，梳理一下soc\_version相关的各类概念：

| 对象名称 | 赋值来源 | 优化策略 |
| --- | --- | --- |
| soc\_version | 1、910C之前的芯片通过halGetDeviceInfo的INFO\_TYPE\_VERSION查询出INT64的hardwareVersion值。hardwareVersion的不同bit代表芯片的架构/型号，可以再根据PLAT\_GET\_ARCH(架构)、PLAT\_GET\_CHIP（芯片型号）、PLAT\_GET\_VER（PG版本）来拼出soc\_version字符串；2、910C和之后的芯片，通过bios弹性配置文件可以直接从halGetSocVersion读出AscendXXX具体芯片型号的字符串 | 仅保留910C之前芯片的hardwareVersion到soc\_version的转换表 |
| archType\_ | 通过PLAT\_GET\_ARCH从hardwareVersion获取，枚举类型rtArchType\_t，其实是达芬奇AIC\_VERSION | rtModelCheckCompatibility接口需要芯片om文件里校检AICORE指令级版本，可以替换从Ascendxxx.ini里获取NPU\_ARCH， 对应ini文件的Arc\_Type字段。因此archType\_和对应的枚举可以删除了 。Arch TYPE的枚举也可以删掉了。|
| socType\_ | 其实就是字符串soc\_version的枚举值版本，枚举值rtSocType\_t | 删除 |
| chipType\_ | 这才是Runtime代码中所关心的架构型号，枚举值rtChipType\_t。CLOUD/DC/CLOUD\_V2等 | 继续从驱动hal接口读取chipType |
| platformType\_ | 本质和rtSocType\_t是一个东西，枚举值都一样。rtPlatformType\_t | 删除 |
| hardwareChipType | 就是chipType\_ | 删除 |
| archVersionMap\_ | 为获取platformType\_的中间产物 | 删除 |
| platformConfigMap | A5引入的，为了获取A5不同PG芯片的L2 size | 删除，使用Ascendxxx.ini里的规格 |

此外，RTS存在soc version命名的内置算子，需要将目录名修改为对应的npu-arch。950对应的arch是dav\_3510。

```
feature
└── cce_file / ascend910_95
```

##### 3.1.4.6 SF\_01\_068\_SR\_0002 DVPP领域实现设计

```cpp
// 检查当前版本，不支持的版本不进行初始化
auto iter = options.find(ge::SOC_VERSION);
DVPP_CHECK_IF_THEN_DO(iter == options.end(),
    DVPP_REPORT_INNER_ERROR("can not find [%s]", ge::SOC_VERSION.c_str());
    return ge::FAILED);

DVPP_CHECK_IF_THEN_DO(!IsSocVersionSupported(iter->second),
    DVPP_ENGINE_LOG_EVENT("dvpp engine do not support");
    return ge::SUCCESS);
```

DVPP SOC\_VERSION的使用场景：GE引擎调用DVPP\_ENGINE初始化时，根据芯片类型判断是否要进行初始化（4.1.1包）。

**修改方案1：（经决策，选择方案1，不修改）**

DVPP入图算子只在A2/A3支持，长期日落。代码白名单判断了A2/A3，后续新增芯片不用修改，且只有3处使用，决策不修改。

**修改方案2：（软件特性不合适放到platform信息中）**

在支持该特性的芯片的配置ini中，增加`support_dvpp_engine`属性（在不支持的芯片不加该属性），platform\_info接口根据是否存在该属性判断是否支持。

##### 3.1.4.7 SF\_01\_068\_SR\_0002 维测领域实现设计

当前维测框架中只有dump组件调用了`rtGetSocVersion`获取SocVersion，主要有两个场景：

1. npucoredump场景获取SocVersion后，调用`fe::PlatformInfoManager`的方法获取AIC、AIV的数量、AIC内部buffer大小
2. 算子统计模式场景SocVersion后，调用`fe::PlatformInfoManager`的方法获取AIC、AIV的数量、AIC内部buffer大小
3. l0 exception dump场景获取SocVersion，用于区分芯片形态后将MC2的workspace转换为不同的结构体

场景1和2，dump没有判断SocVersion的值，所以不受后续SocVersion名称变化的影响。

场景3对SocVersion做了判断，需要做整改：

> 后续l0 exception dump只支持对第一层tensor的dump处理，不再进一步解析tensor内部的二级指针，如果算子有特殊的dump需求，通过注册自定义的异常回调函数实现。

##### 3.1.4.8 SF\_01\_068\_SR\_0002 AMCT领域实现设计

AMCT领域soc\_version的使用场景：

基于`ge::graph`的量化压缩工具，在配置文件解析时，根据芯片类型白名单管理，判断能否基于此芯片做量化。

**修改方案：**

采用黑名单方式管理业务支持的soc\_version，避免每增加一款芯片都要更改代码。

##### 3.1.4.9 SF\_01\_068\_SR\_0002 platformInfo领域实现设计

当前从platformInfo中查询芯片规格，步骤较为繁琐，需要上层先拿到soc version并进行platformInfo的实例化：

```cpp
// 从Runtime获取当前芯片型号名
const char * socVersion = aclrtGetSocName();

// 初始化芯片数据库，将安装包中的ini配置读入到内存
fe::PlatformInfoManager::Instance().InitializePlatformInfo();

// 根据socVersion获取platformInfo对象
fe::OptionalInfos optInfos;
fe::PlatFormInfos platInfos;
fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, platInfos, optInfos);

// 从platformInfo对象中读出ini中所关心的芯片能力
platInfos->GetPlatformRes("SoCInfo", "ai_core_cnt", num);
```

刘斌会对platform那边lijunyu进行串讲去，他那边会做一些优化。

可以进行如下优化：

1. 由于安装包里芯片ini文件越来越多，实际上同一时刻仅需要读取一份ini文件到内存即可
2. platforminfo提供接口，传入soc version后，仅读取该芯片型号的ini配置到内存中，并返回platformInfos对象。
3. 插卡在线场景，Runtime在RT实例初始化时从驱动读取soc version，然后调用platformInfo接口获取对应芯片型号的platformInfos对象，并缓存
4. 离线场景下，需要支持进程不退出时，上层多次调用rtSetSocVersion接口。Runtime发现首次调用setSocVersion或soc version发生变化时，需要调用platformInfo接口获取最新指定的soc version的platformInfos对象，并缓存。
5. platforminfo提供的接口按需维护ini配置，只缓存要查询的soc version的芯片配置，并建立对应的map

Runtime对外提供的接口原型：

```cpp
rtError_t rtGetSocSpec(const char* label, const char* key, char* val, const uint32_t maxLen)
```

优化后的上层调用逻辑如下：

```cpp
// 从Runtime接口中读出当前进程使用的芯片的芯片规格
char *strNum[32];
rtGetSocSpec("SoCInfo", "ai_core_cnt", strNum, 32);
```

此外，芯片的ini里还需要新增NPU\_ARCH等字段，具体见：
<https://onebox.huawei.com/v/524ce2f6655a24539224e52030d41434?type=1&sheet=ini%E6%96%B0%E5%A2%9E%E5%AD%97%E6%AE%B5%E6%B1%87%E6%80%BB>

其中NPU\_ARCH的定义见：
<https://onebox.huawei.com/v/6f50fe892489cf8724c89c24387cf03c?type=0>

此外，当前ini里的AICoreMemoryRates由于速率的计算公式存疑，且算子开发不应该关心具体的rate数字，架构师要求下线该信息。涉及到周边领域都需要删除对该字段的使用。

##### 3.1.4.10 SF\_01\_068\_SR\_0002 PyPTO实现设计

目前PyPTO的硬件信息Platform为单独维护，以下分析假设PyPTO编译时，使用的Platform的信息与CANN中的Platform一致：

PyPTO前端主要是数据驱动描述数据流，跟芯片无关。主要涉及到需要感知芯片的是Pass / Machine / Codegen以及Model；主要使用的硬件能力如下：

- **Machine：** 主要涉及到不同版本的寄存器映射以及地址映射的，使用不同芯片的driver接口（使用的driver接口应该替换成RTS接口，RTS会屏蔽device\_id从usrid到logicid等的映射）；aicpu代码中的版本区分，从host侧带下来
- **Codegen：** 入口根据芯片信息直接区分不同的架构
- **Pass：** 主要根据芯片架构知道同步插入，数据通路等信息
- **Model：** 根据不同的芯片版本，获取不同的model文件

总体上看，除了Pass实际使用了数据通路等信息，其余的均可以通过NPU\_ARCH来区分；

其中数据通路可以使用platform中的data\_move指令获取是否支持：

```ini
129=Intrinsic_data_move_out2l1|u8,s8,f16,u16,s16,f32,s32,u32
130=Intrinsic_data_move_out2l0a|u8,s8,f16,u16,s16,f32,s32,u32
131=Intrinsic_data_move_out2l0b|u8,s8,f16,u16,s16,f32,s32,u32
132=Intrinsic_data_move_l12l0a|u8,s8,f16,u16,s16,f32,s32,u32
133=Intrinsic_data_move_l12l0b|u8,s8,f16,u16,s16,f32,s32,u32
134=Intrinsic_data_move_l12out|u8,s8,f16,u16,s16,f32,s32,u32
135=Intrinsic_data_move_l12bt|u8,s8,f16,u16,s16,f32,s32,u32
136=Intrinsic_data_move_transpose_l12l0a|u8,s8,f16,u16,s16,f32,s32,u32
137=Intrinsic_data_move_transpose_l12l0b|u8,s8,f16,u16,s16,f32,s32,u32
```

核数以及内存信息均可以获取：

```ini
[version]
SoC_version=Ascend910B2
Short_SoC_version=Ascend910B
AIC_version=AIC-C-220
CCEC_AIC_version=dav-c220-cube
CCEC_AIV_version=dav-c220-vec
CCEC_CUBE_version=dav-c220-cube
CCEC_VECTOR_version=dav-c220-vec
Compiler_aicpu_support_os=true
Arch_type=4

[SoCInfo]
ai_core_cnt=24
cube_core_cnt=24
vector_core_cnt=48
ai_cpu_cnt=4
memory_type=
memory_size=68719476736
l2_type=0
l2_size=201326592
l2PageNum=64
prefetch_num=8
ffts_mode=ffts-plus
core_type_list=CubeCore,VectorCore
cube_vector_combine=split
hardware_sync_betweencore=1
vir_type_list=2,3,6,12,24

[AICoreSpec]
cube_freq=1800
cube_m_size=16
cube_n_size=16
cube_k_size=16
vec_calc_size=128
l0_a_size=65536
l0_b_size=65536
l0_c_size=131072
l1_size=524288
fb0_size=2048
fb1_size=1024
fb2_size=2048
fb3_size=2048
bt_size=1024
smask_buffer=0
ub_size=196608
ubblock_size=32
ubbank_size=4096
ubbank_num=64
ubburst_in_one_block=32
ubbank_group_num=16
unzip_engines=4
unzip_max_ratios=64
unzip_channels=2
unzip_is_tight=1
support_fixpipe=1
sparsity=1
```

##### 3.1.4.11 SF\_03\_004\_SR\_0021 编译器领域实现设计

**任务1：** 如果进行device编译，用户如果不设置`--npu-arch`、`--soc-arch`、`--cce-aicore-arch`，直接编译报错。

```cpp
// clang/lib/Driver/Driver.cpp

      // Default AICore Arch
      AICoreArch = CCEAICoreArch::DAV_M100;

      if (Arg *CCEArchArg = Args.getLastArg(options::OPT_cce_aicore_arch_EQ)) {
        const StringRef ArchStr = CCEArchArg->getValue();
        AICoreArch = StringToCCEAICoreArch(ArchStr);
        if (AICoreArch == CCEAICoreArch::UNKNOWN) {
          C.getDriver().Diag(clang::diag::err_drv_cce_bad_arch) << ArchStr;
          return true;
        }
      }/*需要在else条件直接报错*/

// clang/lib/Basic/Targets/HiIPU.cpp
HiIPUTargetInfo::HiIPUTargetInfo(const llvm::Triple &Triple,
                                 const TargetOptions &Opts,
                                 unsigned TargetPointerWidth)
    : TargetInfo(Triple) {
  assert((TargetPointerWidth == 64) &&
         "HiIPU only supports 32- and 64-bit modes.");

  TLSSupported = false;
  AddrSpaceMap = &HiIPUAddrSpaceMap;
  UseAddrSpaceMapMangling = false;

  // Define available target features
  // These must be defined in sorted order!
  NoAsmVariants = true;
  DeviceAICore = CCEAICoreArch::DAV_M100;       // 不设置情况下的默认值
  Version = CCEVersion::CCE_10;
```

注意事项：

- 确认当前default case的是否有报错；
- 确认`--npu-arch`、`--soc-arch`、`--cce-aicore-arch`是不是都报错；

**任务2：** 用户使用`--npu-soc`选项，通过runtime接口查询`--npu-arch`。

CANN包的路径使用`$ASCEND_HOME_PATH/compiler/data/platform_config/{soc-arch}.ini`查询。

```
(base)[root@tbe platform_config]ls
AS31XMX1.ini        Ascend310B3.ini  Ascend610Lite.ini    Ascend910_9392.ini  Ascend910_9578.ini  Ascend910_9587.ini  Ascend910_9599.ini  Ascend910B4.ini   BS9SX1AC.ini    MC62CM12AA.ini
Ascend031.ini       Ascend310B4.ini  Ascend910_5591.ini   Ascend910_950z.ini  Ascend910_9579.ini  Ascend910_9588.ini  Ascend910A.ini      Ascend910B.ini    BS9SX2AB.ini
Ascend035A.ini      Ascend310P1.ini  Ascend910_9362.ini   Ascend910_9572.ini  Ascend910_957b.ini  Ascend910_9589.ini  Ascend910B1.ini     Ascend910PremiumA.ini  BS9SX2AA.ini  SD3403.ini
Ascend035B.ini      Ascend310P3.ini  Ascend910_9372.ini   Ascend910_9574.ini  Ascend910_957d.ini  Ascend910_958a.ini  Ascend910B2C.ini    Ascend910ProA.ini Hi3796CV300CS.ini
Ascend035.ini       Ascend310P5.ini  Ascend910_9381.ini   Ascend910_9575.ini  Ascend910_9581.ini  Ascend910_958b.ini  Ascend910B2.ini     Ascend910ProB.ini Hi3796CV300ES.ini
Ascend310B1.ini     Ascend310P7.ini  Ascend910_9382.ini   Ascend910_9576.ini  Ascend910_9582.ini  Ascend910_9591.ini  Ascend910B3.ini     BS9SX1AA.ini      MC61AM21AA.ini
Ascend310B2.ini     Ascend310L.ini   Ascend910_9391.ini   Ascend910_9577.ini  Ascend910_9584.ini  Ascend910_9592.ini  Ascend910B4-1.ini   BS9SX1AB.ini      MC61AM21AB.ini
```

- 修改如下逻辑，对于npu-soc选项，直接在路径使用`$ASCEND_HOME_PATH/compiler/data/platform_config/{soc-arch}.ini`查询

```cpp
// clang/lib/Driver/Driver.cpp
  if (substituteArchStrWIthNPUInfo(CCEArchStr, Args)) {
    MakeArchArg(const_cast<InputArgList &>(Args), Opts, CCEArchStr, false);
  }
```

- 环境变量`$ASCEND_HOME_PATH`没有、找不到文件、打开文件失败、查找npu-arch字段失败，均报错。

### 3.1.5 接口设计

详见实现设计章节里各领域的分析

### 3.1.6 可靠性

soc version优化不涉及可靠性

### 3.1.9 其它 DFX 设计
#### 3.1.9.2 易用性

本次soc version优化就是为了达到开源开放后，各组件代码易于维护，易于外部开发者修改CANN代码的目的
