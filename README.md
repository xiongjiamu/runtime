# runtime（运行时）

## 🔥Latest News

- [2025/12] runtime项目首次上线。

## 概述

本仓提供CANN运行时组件和维测功能组件。
- Runtime组件：提供Ascend NPU运行时用户编程接口和运行时核心实现，包括设备管理、流管理、Event管理、内存管理、任务调度等功能。 
- 维测功能组件：包括性能数据采集、模型和算子Dump、日志、错误日志记录等功能。
    - 性能调优（msprof）模块：进行性能调优时，可以使用性能调优工具来采集和分析运行在昇腾AI处理器SoCNPU IP加速器上的AI任务各个运行阶段的关键性能指标，用于可根据输出的性能数据，快速定位软、硬件性能瓶颈，提升AI任务性能分析的效率。
    - 精度调试（adump）模块：提供Ascend NPU运行时用户Dump单算子或模型（每一层算子）的输入/输出数据，用于与指定算子或模型进行对比，定位精度问题；提供Ascend NPU运行异常时Dump异常算子的输入/输出数据、Workspace信息，Tiling信息，用于分析AI Core Error问题。
    - 日志（log）模块：日志提供记录进程执行过程信息的能力，在其他进程运行时，日志的接口提供进程打印和落盘日志的功能，方便系统故障的诊断分析，快速实现问题定位。该模块下的msnpureport为命令行工具，支持导出device侧日志和查询设置device侧状态等功能。

## 版本配套

本项目源码会跟随CANN软件版本发布，关于CANN软件版本与本项目标签的对应关系请参阅[release仓库](https://gitcode.com/cann/release-management)中的相应版本说明。
请注意，为确保您的源码定制开发顺利进行，请选择配套的CANN版本与Gitcode标签源码，使用master分支可能存在版本不匹配的风险。

## 目录结构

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
  ├── third_party                                    # 依赖包相关文件
  ......
  ├── CMakeLists.txt                                 # 构建编译配置文件
  ├── build.sh                                       # 项目工程编译脚本
  ```


## 源码编译&部署

### Runtime仓整包源码编译

#### 前提条件

使用本项目前，请确保如下基础依赖、NPU驱动和固件已安装。

1. **安装依赖**

    本项目源码编译用到的依赖如下，请注意版本要求。

    - python >= 3.7.0
    - pip3
    - gcc >= 7.3.0, <= 13
    - cmake >= 3.16.0
    - ccache
    - autoconf
    - gperf
    - libtool
    - asan （仅执行UT时依赖。asan通常不需要单独安装，已集成在gcc中，如需要单独安装asan，请确保与gcc版本兼容，例如gcc 9.5.0匹配libasan6版本。）
    - googletest（仅执行UT时依赖，建议版本 release-1.14.0。若环境中未安装，ut执行脚本会下载）

    上述依赖包（asan/googletest除外）可通过项目根目录下install_deps.sh安装，命令如下。
    本脚本通过uname命令检测操作系统类型，针对已知的部分Debian、Red Hat系列（包括RHEL和Fedora）、EulerOs以及macOS系统，脚本进行了相应的适配处理。
    由于linux发行版本众多，脚本无法穷举所有可能的情况，因此若提示不支持系统，请参考该文件自行适配，我们欢迎您将成功调测的适配代码贡献到本代码仓库：
    ```bash
    bash install_deps.sh
    ```

2. **安装驱动与固件（运行态依赖）**

    若仅编译runtime包，可跳过本操作步骤。
    运行Runtime时必须安装驱动与固件。
    请参阅[release仓库](https://gitcode.com/cann/release-management)中CANN版本的版本配套，安装相应的HDK包。
    通过如下方式验证驱动安装是否正常
    ```bash
    # 运行npu-smi, 若能正常显示设备信息，则驱动正常。
    npu-smi info
    ```

#### 环境准备

1. **安装CANN toolkit包**

    单击[下载链接](https://ascend.devcloud.huaweicloud.com/cann/run/software/8.5.0-beta.1)，根据实际环境架构，获取对应的`Ascend-cann-toolkit_${cann_version}_linux-${arch}.run`包。

    ```bash
    # 确保安装包具有可执行权限
    chmod +x Ascend-cann-toolkit_${cann_version}_linux-${arch}.run
    # 安装命令
    ./Ascend-cann-toolkit_${cann_version}_linux-${arch}.run --full --force --quiet --install-path=${install_path}
    ```
    - \$\{cann\_version\}：表示CANN包版本号。
    - \$\{arch\}：表示CPU架构，如aarch64、x86_64。
    - \$\{install\_path\}：表示指定安装路径，可选，root用户默认安装在`/usr/local/Ascend`目录，普通用户默认安装在当前目录。

2. **配置环境变量**
	
	根据实际场景，选择合适的命令。

    ```bash
    # 默认路径安装，以root用户为例（非root用户，将/usr/local替换为${HOME}）  
    source /usr/local/Ascend/cann/set_env.sh
    # 指定路径安装
    # source ${install_path}/cann/set_env.sh
    ```

3. **下载源码**

    ```bash
    # 下载项目源码，以master分支为例
    git clone https://gitcode.com/cann/runtime.git
    ```

#### 编译安装

`Runtime`提供一键式编译能力，可通过如下命令进行编译：

```bash
export CMAKE_TLS_VERIFY=0
bash build.sh
```
更多编译参数可以通过`bash build.sh -h`查看。

编译完成之后会在`build_out`目录下生成`cann-npu-runtime_<version>_linux-<arch>.run`软件包。
\<version>表示版本号。
\<arch>表示操作系统架构，取值包括x86_64与aarch64。
可执行如下命令安装编译生成的Runtime软件包：

```bash
./cann-npu-runtime_<version>_linux-<arch>.run --full --install-path=${install_path}
```
- \$\{version\}：表示run包版本号。
- \$\{arch\}：表示CPU架构，如aarch64、x86_64。
- \$\{install\_path\}：表示指定安装路径，可选，默认安装在`/usr/local/Ascend`目录。

安装完成之后，用户编译生成的Runtime软件包会替换已安装CANN开发套件包中的Runtime相关软件。
如果安装后，需要验证功能，请务必参考 "关于签名的补充说明" 进行操作。
                                       
#### 关于签名的补充说明

* 本仓编译产生`cann-npu-runtime_<version>_linux-<arch>.run`软件包中含有`cann-tsch-compat.tar.gz`（Runtime兼容升级包)。
* `cann-tsch-compat.tar.gz`会在业务启动时加载至Device，加载过程中默认会由驱动进行安全验签，确保包可信。
* 开发者下载本仓源码自行编译产生`cann-tsch-compat.tar.gz` 采用社区证书签名头，为此采用关闭驱动安全验签的机制。
* 关闭验签方式：</br>
配套使用HDK 25.5.T2.B001或以上版本，并通过该HDK配套的npu-smi工具关闭验签。详见[设置自定义验签能力使能状态](https://support.huawei.com/enterprise/zh/doc/EDOC1100540362/3152813c?idPath=23710424|251366513|254884019|261408772|252764743), [设置验签模式](https://support.huawei.com/enterprise/zh/doc/EDOC1100540362/a484ba7b?idPath=23710424|251366513|254884019|261408772|252764743)命令文档，以root用户在物理机上执行。 </br>
以device 0为例 (其中 -i 后面的参数是device id）：
    ```bash
  npu-smi set -t custom-op-secverify-enable -i 0 -d 1     # 使能自定义验签
  npu-smi set -t custom-op-secverify-mode -i 0 -d 0      # 设置成"关闭验签"模式
 	```
  
## 本地验证 

编译完成后，用户可以进行开发测试（DT：Development Testing），验证项目功能是否正常。
> 说明：执行UT用例依赖googletest单元测试框架，详细介绍参见[googletest官网](https://google.github.io/googletest/advanced.html#running-a-subset-of-the-tests)，生成代码覆盖率报告需要独立安装lcov软件（如果由于lcov工具版本的原因出现报错，请根据提示修改脚本相关内容，选择合适的参数进行适配）。

编译执行`UT`测试用例：

```bash
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c
```
- `--ut`可以指定需要执行的`tests/ut`目录下的用例文件，例如`acl、runtime`等;
- `--target`可以指定需要执行的用例文件编译出来的目标二进制文件（可能有多个），例如acl用例可以使用`tests/ut/acl/CMakeLists.txt`文件中定义的`ascendcl_utest`；runtime用例可以使用`tests/ut/runtime/runtime/CMakeLists.txt`文件中定义的`runtime_utest_task_910B`，执行runtime全量用例则需要指定target为`runtime_ut`;
- `-c`可以获取覆盖率（如无需获取覆盖率，可省略此参数）。

UT测试用例编译输出目录为`build`，如果想清除历史编译记录，可以执行如下操作：

```bash
rm -rf build_ut/ output/ build/
```
注：`tests/build_ut.sh`脚本支持的详细命令参数可以通过`bash tests/build_ut.sh -h`查看。

**接下来可参考[样例运行](example/README.md)尝试运行样例**。

## 相关信息
- [贡献指南](CONTRIBUTING.md)
- [安全声明](SECURITY.md)
- [许可证](LICENSE)
