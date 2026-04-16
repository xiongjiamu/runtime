# 0_snapshot_management

## 概述

本示例演示运行时快照回调注册、状态备份和恢复流程。

## 功能说明

- 为 LOCK / BACKUP / RESTORE / UNLOCK 阶段注册统一的快照回调。
- 按 `RUNNING -> LOCKED -> BACKED_UP -> LOCKED -> RUNNING` 的状态流转执行一次完整的备份与恢复流程。
- 最后注销全部回调并完成资源释放。

## 产品支持情况

本样例支持以下产品：

| 产品 | 是否支持 |
| --- | --- |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 说明

在未启用快照管理能力的环境中，`aclrtSnapShotProcessBackup` 和 `aclrtSnapShotProcessRestore` 可能返回 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT (207000)`。样例当前会将这些情况记录为告警，并在需要时执行解锁、反注册回调以及资源清理，随后正常退出。

样例中的恢复路径遵循接口文档的状态约束：`aclrtSnapShotProcessBackup` 成功后，进程处于 `BACKED_UP` 状态；在调用 `aclrtSnapShotProcessRestore` 前不会额外执行 `aclrtSnapShotProcessUnlock`，以保证恢复时仍满足 `BACKED_UP` 前置条件。


## 编译运行

环境安装详情以及运行详情请见 example 目录下的 [README](../../../README.md)。

运行步骤如下：

```bash
# ${install_root} 替换为 CANN 安装根目录，默认安装在`/usr/local/Ascend`目录
source ${install_root}/cann/set_env.sh
export ASCEND_INSTALL_PATH=${install_root}/cann

# 编译运行
bash run.sh
```
## CANN RUNTIME API

在本样例中，涉及的关键功能点及其关键接口如下所示：
- 初始化
    - 调用 `aclInit` 和 `aclFinalize` 接口完成 ACL 初始化与去初始化。
    - 调用 `aclrtSetDevice` 和 `aclrtResetDeviceForce` 接口管理 Device。
- 快照回调管理
    - 调用 `aclrtSnapShotCallbackRegister` 接口为 LOCK、BACKUP、RESTORE 和 UNLOCK 阶段注册快照回调。
    - 调用 `aclrtSnapShotCallbackUnregister` 接口注销快照回调。
- 快照备份与恢复
    - 调用 `aclrtSnapShotProcessLock` 和 `aclrtSnapShotProcessUnlock` 接口对快照流程进行加锁与解锁。
    - 调用 `aclrtSnapShotProcessBackup` 接口将进程状态从 `LOCKED` 推进到 `BACKED_UP`，再调用 `aclrtSnapShotProcessRestore` 接口将状态恢复到 `LOCKED`，最后解锁回到 `RUNNING`。

## 已知 issue

暂无。
