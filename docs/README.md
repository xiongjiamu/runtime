&lt;!-- ==================== HERO 区域 ==================== --&gt;
&lt;p align="center"&gt;
  &lt;img src="https://img.shields.io/badge/CANN-Runtime-FF0000?style=for-the-badge&logo=huawei&logoColor=white" alt="CANN Runtime"/&gt;
  &lt;img src="https://img.shields.io/badge/Version-8.0.RC1-blue?style=for-the-badge" alt="Version"/&gt;
  &lt;img src="https://img.shields.io/badge/Ascend-310%2F310P%2F910-00C853?style=for-the-badge" alt="Chips"/&gt;
  &lt;img src="https://img.shields.io/badge/Language-C%2FC%2B%2B%2FPython-FF6F00?style=for-the-badge" alt="Languages"/&gt;
  &lt;img src="https://img.shields.io/badge/License-Apache%202.0-2962FF?style=for-the-badge" alt="License"/&gt;
&lt;/p&gt;

&lt;h1 align="center"&gt;CANN Runtime&lt;/h1&gt;

&lt;p align="center"&gt;
  &lt;b&gt;昇腾 AI 处理器轻量级运行时环境 · 端云一致 · 高性能推理&lt;/b&gt;
&lt;/p&gt;

&lt;p align="center"&gt;
  &lt;a href="#-3分钟快速开始"&gt;⚡ 3分钟开始&lt;/a&gt; ·
  &lt;a href="#-文档导航"&gt;📚 文档&lt;/a&gt; ·
  &lt;a href="#-核心能力矩阵"&gt;🧩 能力&lt;/a&gt; ·
  &lt;a href="#-适用场景"&gt;🎯 场景&lt;/a&gt;
&lt;/p&gt;

---

&gt; 🚀 **一句话定位**  
&gt; CANN Runtime 是昇腾 AI 处理器的核心运行时底座，提供**模型加载、推理执行、内存管理、异步流控制**等能力，一套 API 同时支持云端开发与边缘部署（Ascend 310/310P/910）。

---

&lt;!-- ==================== 文档导航卡片 ==================== --&gt;
## 📚 文档导航

&lt;table width="100%"&gt;
&lt;tr&gt;
&lt;td width="33%" valign="top" align="center"&gt;

### ⚡ 快速入门
**5 分钟上手**

从环境搭建到第一个可运行的 Runtime 程序，包含 Hello World 与模型推理完整示例。

👉 [进入快速入门](01_quick_start/quick_start.md)

&lt;/td&gt;
&lt;td width="33%" valign="top" align="center"&gt;

### 📖 编程指南
**深度开发手册**

涵盖初始化、内存管理、异步任务执行、ACL Graph、多设备编程等进阶主题。

👉 [进入编程指南](02_dev_guide/00_dev_guide.md)

&lt;/td&gt;
&lt;td width="33%" valign="top" align="center"&gt;

### 📋 API 参考
**接口速查手册**

完整的 Runtime API 功能说明、参数定义、返回值及使用示例，开发必备字典。

👉 [进入 API 参考](03_api_ref/api_ref.md)

&lt;/td&gt;
&lt;/tr&gt;
&lt;/table&gt;

---

&lt;!-- ==================== 3分钟快速开始 ==================== --&gt;
## ⚡ 3 分钟快速开始

复制以下命令，5 步验证你的 Runtime 环境：

```bash
# 1. 设置环境变量
source /usr/local/Ascend/ascend-toolkit/set_env.sh

# 2. 验证设备
npu-smi info

# 3. 编译示例
g++ hello_runtime.cpp -o hello_runtime \
  -I$ASCEND_HOME_PATH/runtime/include \
  -L$ASCEND_HOME_PATH/runtime/lib64 \
  -lascendcl -laclruntime -std=c++11

# 4. 运行
./hello_runtime

# 5. 预期看到：✓ Runtime 初始化成功
```
💡 没装环境？ 先看 快速入门 → 环境准备

| 能力域     | 核心功能                      | 关键 API                                                    | 适用场景          |
| ------- | ------------------------- | --------------------------------------------------------- | ------------- |
| 🔧 初始化  | Runtime 环境初始化、设备发现与配置     | aclInit aclrtSetDevice aclrtGetDeviceCount                | 程序入口、多设备选择    |
| 💾 内存管理 | Device/Host 内存分配、数据搬运、内存池 | aclrtMalloc aclrtMemcpy aclrtMallocHost                   | 输入输出缓冲区、大数据搬运 |
| 🌊 流与异步 | Stream 创建、异步执行、事件同步       | aclrtCreateStream aclrtSynchronizeStream aclrtCreateEvent | 流水线并行、多任务并发   |
| 🧠 模型推理 | OM 模型加载、执行、描述信息查询         | aclmdlLoadFromFile aclmdlExecute aclmdlGetDesc            | 图像分类、目标检测、NLP |
| 🔌 算子执行 | 单算子直接调用、动态 Shape 支持       | aclopExecute aclopCompile                                 | 自定义算子调试、动态图   |
| 📡 图执行  | ACL Graph 构图与执行           | aclgrphBuildModel aclgrphCreateGraph                      | 静态图优化、整图下沉    |


| 阶段    | 目标                     | 推荐文档                      | 预计时间   |
| ----- | ---------------------- | ------------------------- | ------ |
| 🌱 新手 | 理解 Runtime 是什么，跑通第一个程序 | 快速入门 → 简介 + Hello World   | 30 min |
| 🔧 进阶 | 掌握内存管理、Stream 异步、多设备编程 | 编程指南 → 内存管理 + 异步执行        | 2 h    |
| 🚀 实战 | 完成模型推理全流程，性能调优         | 快速入门 → 典型场景 + 编程指南 → 性能优化 | 4 h    |
| 📋 字典 | 开发中随时查阅 API 定义与参数      | API 参考                    | 随查随用   |


<!-- ==================== 适用场景表格 ==================== -->
🎯 适用场景
<table width="100%">
<tr>
<td width="25%" align="center">
🖼️ 图像分类
ResNet / ViT 等 CNN/Transformer 模型推理
</td>
<td width="25%" align="center">
🎯 目标检测
YOLO / RCNN 系列实时检测
</td>
<td width="25%" align="center">
🗣️ 语音识别
WaveNet / Conformer 语音处理
</td>
<td width="25%" align="center">
📝 NLP 推理
BERT / GPT 等大语言模型推理
</td>
</tr>
<tr>
<td width="25%" align="center">
☁️ 云端服务
高并发推理服务部署
</td>
<td width="25%" align="center">
📦 边缘设备
Ascend 310/310P 嵌入式 AI
</td>
<td width="25%" align="center">
🔄 云边协同
统一模型，多端部署
</td>
<td width="25%" align="center">
⚡ 自定义算子
Ascend C 算子 + Runtime 调用
</td>
</tr>
</table>


<!-- ==================== 底部链接 ==================== -->

<p align="center">
  <b>相关资源</b><br>
  <a href="https://www.hiascend.com">昇腾社区</a> ·
  <a href="https://gitee.com/ascend/samples">样例代码仓库</a> ·
  <a href="https://www.hiascend.com/document">完整文档中心</a>
</p>
<p align="center">
  <sub>CANN Runtime 文档 | 华为昇腾 | Apache 2.0 License</sub>
</p>






# Runtime文档
Runtime文档包括快速入门、编程指南、API参考部分的内容，如下所示：

⦁ [快速入门](01_quick_start/quick_start.md)：介绍Runtime的基本功能、编程模型以及关键概念等。

⦁ [编程指南](02_dev_guide/00_dev_guide.md)：介绍了如何基于Runtime API进行初始化、内存管理、异步任务执行、ACL Graph、多设备编程等。

⦁ [API参考](03_api_ref/api_ref.md)：介绍了Runtime API的功能、参数及使用说明等。