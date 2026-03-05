# CUDA P2P Atomic 能力测试工具说明

本项目提供一个简单的 CUDA 测试程序，用于检查多 GPU 之间的 P2P（Peer-to-Peer）连通性，以及 **P2P 原子操作（atomic）能力**。

对应源码：`p2p_atomic_test.cu`  
对应可执行文件：`p2p_atomic_test`

## 1. 程序功能

程序会对每个 GPU 对（`src -> dst`）输出：

- `canAccessPeer`：`cudaDeviceCanAccessPeer` 结果。
- `enablePeerAccess`：是否成功执行 `cudaDeviceEnablePeerAccess`。
- `AccessSupported`：`cudaDeviceGetP2PAttribute(cudaDevP2PAttrAccessSupported)`。
- `NativeAtomicSupported`：`cudaDeviceGetP2PAttribute(cudaDevP2PAttrNativeAtomicSupported)`。
- `OnlyPartialNativeAtomicSupported`：`cudaDeviceGetP2PAttribute(cudaDevP2PAttrOnlyPartialNativeAtomicSupported)`。
- `PerformanceRank`：链路性能等级（数值越小通常越好）。
- `atomic-capabilities`：`cudaDeviceGetP2PAtomicCapabilities` 对每种 atomic 操作返回的位掩码（十六进制 + 文本解码）。

程序还会打印 CUDA Runtime 与 Driver 版本，便于排查版本兼容问题。

## 2. 为什么同时查两个 API

你提出的问题非常关键：

- 先查 `cudaDeviceGetP2PAttribute`：这是“链路级/汇总级”能力信息。
- 再查 `cudaDeviceGetP2PAtomicCapabilities`：这是“操作级细粒度”能力信息。

两者并不完全等价。`NativeAtomicSupported=1` 表示链路支持原生原子操作，但最终每种操作（如 `IntAdd`、`CAS`、`FAdd`）是否可用，需要看 `cudaDeviceGetP2PAtomicCapabilities` 返回的掩码。

## 3. 已做调查与排查增强

针对你在 A100 + NVLink 上遇到的现象：

> 属性显示支持（yes），但 `getAtomicCap` 返回全 0。

已在程序中加入以下排查点：

1. 打印 Runtime/Driver 版本，检查是否存在版本不匹配。
2. 在查询前尝试 `cudaSetDevice(src)` + `cudaDeviceEnablePeerAccess(dst, 0)`，避免“链路可达但未启用 peer access”带来的误判。
3. 输出每个 atomic 操作的**原始十六进制掩码**，避免仅文本解码时看不清细节。
4. 查询前调用 `cudaGetLastError()` 清理潜在粘滞错误状态。

### 可能原因（按常见度）

- Peer access 没有在对应方向启用（已在程序内尽量自动启用）。
- CUDA Runtime 与 NVIDIA Driver 组合存在行为差异（尤其新 API 在旧驱动上的表现）。
- 平台策略/拓扑限制（如 MIG、虚拟化、fabric 配置）导致细粒度 atomic 能力未暴露。

## 4. 编译方法

在当前目录编译：

```bash
cd /home/administrator/cuda_test
nvcc -O2 -std=c++17 p2p_atomic_test.cu -o p2p_atomic_test
```

如果 `nvcc` 不在 `PATH`：

```bash
/usr/local/cuda/bin/nvcc -O2 -std=c++17 p2p_atomic_test.cu -o p2p_atomic_test
```

## 5. 运行方法

```bash
cd /home/administrator/cuda_test
./p2p_atomic_test
```

## 6. 输出解读建议

重点看某一对 GPU（例如 `GPU 0 -> GPU 1`）：

- `canAccessPeer=1` 且 `AccessSupported=1`：说明 P2P 基本可用。
- `NativeAtomicSupported=1`：链路层面支持 native atomic。
- `atomic-capabilities` 中各操作掩码：
  - `0x0(none)` 表示该操作无可用能力。
  - 非 0 表示支持，文本中会显示如 `signed`、`unsigned`、`scalar32`、`scalar64` 等。

如果出现“`NativeAtomicSupported=1` 但所有操作掩码都为 `0x0`”：

- 先确认 `enablePeerAccess=ok`；
- 再核对 Runtime/Driver 版本；
- 最后检查是否启用了 MIG/虚拟化或特殊 fabric 策略。

## 7. 注意事项

- P2P 与 P2P atomic 都可能是**方向相关**的，请同时看 `A->B` 和 `B->A`。
- 消费级 GeForce（PCIe 场景）常见 `NativeAtomicSupported=0`，这通常是预期行为。
