# ascendc_fatbin_library

## 功能说明

`ascendc_fatbin_library` 是用于编译 AscendC 核函数源码并生成算子二进制文件（fatbin .o）的 CMake 宏。
生成的 .o 文件可通过 [aclrtBinaryLoadFromFile](aclrtBinaryLoadFromFile.md) 接口加载到 Runtime 中执行。

该宏定义在 CANN Toolkit 的 `ascendc.cmake` 文件中，使用前需通过 `include()` 引入：

```cmake
# ASCENDC_CMAKE_DIR 为 ascendc.cmake 所在目录
# 推荐通过以下命令查找：find ${ASCEND_INSTALL_PATH} -name ascendc.cmake
# CANN 8.x 默认路径：${ASCEND_INSTALL_PATH}/compiler/tikcpp/ascendc_kernel_cmake
include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)
```

## 宏签名

```cmake
ascendc_fatbin_library(<target_name> <source_file> [<source_file2> ...])
```

## 参数说明

| 参数 | 说明 |
|------|------|
| `target_name` | 编译目标名称，同时决定产物的输出目录和文件名。 |
| `source_file` | 一个或多个 AscendC 核函数源文件（.cpp 文件）。 |

## 产物路径约定

编译完成后（通过 `cmake --install` 或 `make install`），算子二进制文件输出到：

```
${CMAKE_INSTALL_PREFIX}/fatbin/<target_name>/<target_name>.o
```

例如，若 `CMAKE_INSTALL_PREFIX` 为 `./out`，`target_name` 为 `ascendc_kernels_simple`，则产物路径为：

```
./out/fatbin/ascendc_kernels_simple/ascendc_kernels_simple.o
```

该路径即为 [aclrtBinaryLoadFromFile](aclrtBinaryLoadFromFile.md) 的 `binPath` 参数值。

## 前置依赖

使用该宏前需确保以下环境变量已设置：

| 环境变量 | 说明 |
|---------|------|
| `ASCENDC_CMAKE_DIR` | `ascendc.cmake` 所在目录路径。可通过 `find ${ASCEND_INSTALL_PATH} -name ascendc.cmake` 查找。 |
| `SOC_VERSION` | 目标昇腾 AI 处理器型号（如 `Ascend910B`）。可通过 `npu-smi info` 在设备上查询。 |

## 完整 CMake 示例

```cmake
cmake_minimum_required(VERSION 3.16.0)
project(Kernel_Sample)

# 1. 引入 AscendC 编译宏
set(ASCENDC_CMAKE_DIR $ENV{ASCENDC_CMAKE_DIR})
include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)

# 2. 编译核函数为 fatbin 二进制
file(GLOB KERNEL_FILES ../../kernel_func/add_custom.cpp)
ascendc_fatbin_library(ascendc_kernels_simple ${KERNEL_FILES})

# 3. 编译 Host 侧调用程序
include_directories(${ASCEND_CANN_PACKAGE_PATH}/include)
link_directories(${ASCEND_CANN_PACKAGE_PATH}/lib64)

add_executable(main main.cpp)
target_link_libraries(main PRIVATE ascendcl host_intf_pub)
```

> 完整的端到端示例请参见 [example/kernel/0_launch_kernel](../../example/kernel/0_launch_kernel/)。

## 与其他编译方式的关系

AscendC 核函数有两种主要的编译和调用方式：

| 方式 | 编译 CMake 接口 | 源文件后缀 | 调用方式 | 适用场景 |
|------|---------------|-----------|---------|---------|
| **二进制加载（本宏）** | `ascendc_fatbin_library` | `.cpp` | `aclrtBinaryLoadFromFile` → `aclrtLaunchKernelWithConfig` | 需要精细控制加载/执行流程，或 Runtime 层独立开发 |
| **内核调用符** | `find_package(ASC)` + `project(... LANGUAGES ASC)` | `.asc` 或 `.cpp`（设置 LANGUAGE ASC） | `<<<blockDim, stream>>>` 语法 | 快速验证，AscendC 一体化开发 |

两种方式的底层执行路径相同，`<<<>>>` 语法是对二进制加载方式的封装。详见《AscendC 算子开发指南》中的"编译与运行"章节。
