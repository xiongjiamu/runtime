# 0_stream_ordered_pool

## 概述

本示例演示流序内存池的创建、属性配置以及异步分配释放流程。

## 功能说明

- 创建一个绑定到当前设备的内存池。
- 设置并读取 release threshold 属性。
- 从内存池异步申请一段内存并同步。
- 查询当前预留内存和已使用内存。
- 异步释放内存并销毁内存池。

## 编译运行

环境安装详情以及运行详情请见 example 目录下的 [README](../../../README.md)。

## 运行前环境变量

运行 bash run.sh 前，请先在同一个 shell 中导入以下环境变量：

```bash
# ${install_root} 替换为 CANN 安装根目录，默认安装在`/usr/local/Ascend`目录
source ${install_root}/cann/set_env.sh
export ASCEND_INSTALL_PATH=${install_root}/cann
```
## 相关 API

- aclrtMemPoolCreate / aclrtMemPoolDestroy
- aclrtMemPoolSetAttr / aclrtMemPoolGetAttr
- aclrtMemPoolMallocAsync / aclrtMemPoolFreeAsync
- aclrtSynchronizeStream

## 已知 issue

暂无。
