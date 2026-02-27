# runtime（运行时）

## 🔥Latest News

- [2025/12] runtime项目首次上线。

## 🚀概述

本仓提供CANN运行时组件和维测功能组件。
- Runtime组件：提供Ascend NPU运行时用户编程接口和运行时核心实现，包括设备管理、流管理、Event管理、内存管理、任务调度等功能。 
- 维测功能组件：包括性能数据采集、模型和算子Dump、日志、错误日志记录等功能。
    - 性能调优（msprof）模块：进行性能调优时，可以使用性能调优工具来采集和分析运行在昇腾AI处理器SoCNPU IP加速器上的AI任务各个运行阶段的关键性能指标，用于可根据输出的性能数据，快速定位软、硬件性能瓶颈，提升AI任务性能分析的效率。
    - 精度调试（adump）模块：提供Ascend NPU运行时用户Dump单算子或模型（每一层算子）的输入/输出数据，用于与指定算子或模型进行对比，定位精度问题；提供Ascend NPU运行异常时Dump异常算子的输入/输出数据、Workspace信息，Tiling信息，用于分析AI Core Error问题。
    - 日志（log）模块：日志提供记录进程执行过程信息的能力，在其他进程运行时，日志的接口提供进程打印和落盘日志的功能，方便系统故障的诊断分析，快速实现问题定位。该模块下的msnpureport为命令行工具，支持导出device侧日志和查询设置device侧状态等功能。

## 版本配套

本项目源码会跟随CANN软件版本发布，关于CANN软件版本与本项目标签的对应关系请参阅[release仓库](https://gitcode.com/cann/release-management)中的相应版本说明。
请注意，为确保您的源码定制开发顺利进行，请选择配套的CANN版本与Gitcode标签源码，使用master分支可能存在版本不匹配的风险。

## 🔍目录结构

关键目录结构如下：

  ```
  ├── cmake                                          # 工程编译目录
  ├── docs                                           # 文档介绍
  ├── example                                        # 基于acl接口开发的样例代码
  ├── include                                        # 3.1包整体对外发布的头文件
  |   ├── dfx                                        # dfx相关头文件  
  |   ├── driver                                     # 驱动相关头文件
  |   ├── external                                   # 本仓对外提供的头文件
  |   ......
  ├── pkg_inc                                        # 仓间管控相关头文件 
  ├── scripts                                        # 辅助构建相关文件
  ├── src                                            # 所有3.1包内各模块的源代码
  |   ├── acl                                        # acl对外api存放目录  
  |   ├── dfx                                        # dfx模块目录
  |   |   ├── adump                                  # adump模块目录
  |   |   ├── log                                    # log模块目录
  |   |   ├── msprof                                 # msprof模块目录
  |   |   ├── trace                                  # trace模块目录
  |   |   ......                                     
  |   ├── mmpa                                       # mmpa模块目录
  |   ├── runtime                                    # runtime模块目录
  |   ......
  ├── stub                                           # 打桩相关目录
  ├── tests                                          # UT用例
  ......
  ├── CMakeLists.txt                                 # 构建编译配置文件
  ├── build.sh                                       # 项目工程编译脚本
  ```

## ⚡️快速入门

若您希望快速体验该组件的构建和样例执行，请访问如下文档获取简易教程。

- [构建](docs/BUILD.md)：介绍组件的编译和安装，包括编译成功后利用tests进行本地验证。
- [样例执行](example/README.md)：介绍如何端到端执行样例代码，包括C++和Python样例。

## 📖学习教程

Runtime提供了开发指南、API参考，详细可参见 [Runtime 参考资料](./docs/README.md)。

## 📝相关信息
- [贡献指南](CONTRIBUTING.md)
- [安全声明](SECURITY.md)
- [许可证](LICENSE)
