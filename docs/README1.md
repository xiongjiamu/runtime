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

&lt;!-- ==================== 快速入门内容预览 ==================== --&gt;
## 🎓 快速入门里有什么？

本快速入门包含以下 4 个核心模块，建议按顺序阅读：

&lt;table width="100%"&gt;
&lt;tr&gt;
&lt;td width="25%" valign="top" align="center"&gt;

### 📖 Runtime 简介
**是什么 & 能做什么**

Runtime 的定位、核心功能（Device / Memory / Context / Stream / Event 等）、适用场景，以及与 Ascend 生态的关系。

👉 [快速入门 → 简介](01_quick_start/Runtime简介.md)

&lt;/td&gt;
&lt;td width="25%" valign="top" align="center"&gt;

### 🧩 Runtime 编程模型
**四大核心抽象**

Host-Device 架构、Context / Stream / Task 概念、异步执行机制、典型执行流程图解。

👉 [快速入门 → 编程模型](01_quick_start/Runtime编程模型.md)

&lt;/td&gt;
&lt;td width="25%" valign="top" align="center"&gt;

### 💻 Runtime 入门样例
**Hello World + 模型推理**

从环境验证到第一个可运行程序（Hello World），再到完整模型推理示例。

👉 [快速入门 → 样例](`example/0_quickstart/0_hello_cann/` )

&lt;/td&gt;
&lt;td width="25%" valign="top" align="center"&gt;

### 📚 Runtime 头文件
**API 速查入口**

核心头文件总览（`acl.h` `acl_rt.h` `acl_mdl.h` 等）与高频 API 分类速查。

👉 [快速入门 → 头文件](01_quick_start/quick_start.md#5-runtime-头文件与-api-速览)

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