# ApiMbuf 接口详解

## 1. 先说结论：`mbuf` 是什么

从当前仓库代码看，`mbuf` 没有一处直接写明全称，但结合接口名、驱动层函数名和上层用法，可以比较稳妥地判断：

- `mbuf` 可以理解成 `memory buffer`，也带有类似网络栈 `message buffer / mbuf` 的封装语义。
- 它不是一块“裸内存地址”，而是一个“带元数据的缓冲区句柄”。
- 这个句柄内部至少关联了几类信息：
  - 数据区地址
  - 数据区总大小
  - 当前有效数据长度
  - 私有用户数据区（`priv/user_data`）
  - 链式组织关系（一个 `mbuf` 可以挂到 `mbuf chain` 上）

代码证据：

- `rtMbufPtr_t` 本质是一个不透明句柄：`typedef void *rtMbufPtr_t;`
- 可以通过接口取出数据区地址、总大小、有效长度、私有数据区、链上的节点等，说明它不是单纯的 `void *` 数据指针，而是“buffer 对象句柄”。

相关定义：

- `pkg_inc/runtime/runtime/rt_mem_queue.h`
  - `rtMbufPtr_t` 定义见 `typedef void *rtMbufPtr_t`
  - `rtMemBuffCfg_t`、`rtMemZoneCfg_t` 定义也在这个头文件里

## 2. 整体调用栈

`ApiMbuf` 自己只是抽象接口，真正执行逻辑在驱动层。

通用调用栈如下：

```text
业务/ACL/Runtime 上层代码
  -> rtMbuf* / rtBuff* C 接口
  -> ApiMbuf::Instance()
  -> ApiImplMbuf::Mbuf*
  -> NpuDriver::Mbuf*
  -> halMbuf* / halBuff* 驱动符号
```

更具体一点：

```text
aclrtAllocBuf
  -> aclrtAllocBufImpl
  -> rtMbufAlloc
  -> ApiMbuf::Instance()->MbufAlloc
  -> ApiImplMbuf::MbufAlloc
  -> NpuDriver::MbufAlloc
  -> halMbufAlloc
```

`ApiMbuf::Instance()` 的来源：

- `Runtime::InitApiImplies()` 创建 `apiImplMbuf_`
- `Runtime` 初始化时执行 `apiMbuf_ = apiImplMbuf_`
- `ApiMbuf::Instance()` 再从 `Runtime::Instance()->ApiMbuf_()` 取回这个对象

也就是说：

- `ApiMbuf`：抽象接口
- `ApiImplMbuf`：Runtime 默认实现
- `NpuDriver`：把 Runtime 语义翻译成底层 HAL 调用
- `halMbuf* / halBuff*`：真正和驱动交互

## 3. `rtMemBuffCfg_t` 是什么

`rtMbufInit` 使用的配置结构在 `pkg_inc/runtime/runtime/rt_mem_queue.h`：

```c
typedef struct {
    uint32_t cfgId;
    uint32_t totalSize;
    uint32_t blkSize;
    uint32_t maxBufSize;
    uint32_t pageType;
    int32_t elasticEnable;
    int32_t elasticRate;
    int32_t elasticRateMax;
    int32_t elasticHighLevel;
    int32_t elasticLowLevel;
} rtMemZoneCfg_t;

typedef struct {
    rtMemZoneCfg_t cfg[RT_MEM_BUFF_MAX_CFG_NUM];
} rtMemBuffCfg_t;
```

它表示“内存 Buffer 池/Zone 的初始化配置”，最多配置 `64` 个 zone。

字段含义按代码语义可理解为：

- `cfgId`：zone 编号
- `totalSize`：zone 总大小
- `blkSize`：块大小
- `maxBufSize`：该 zone 允许分配的最大 buffer 大小
- `pageType`：页类型，小页/大页
- `elastic*`：弹性容量相关配置

在 `NpuDriver::MbufInit` 中，这些字段会被逐项拷贝到驱动层 `BuffCfg`，再传给 `halBuffInit`。

## 4. 每个接口的作用、入参、出参、调用栈

下面按 [`api_mbuf.hpp`](/root/target_renew/runtime/src/runtime/core/src/api/api_mbuf.hpp) 里的顺序解释。

---

### 4.1 `MbufInit`

函数原型：

```c++
virtual rtError_t MbufInit(rtMemBuffCfg_t * const cfg) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufInit(rtMemBuffCfg_t *cfg)
```

作用：

- 初始化底层 `mbuf/buffer` 管理能力。
- 本质上会走到 `halBuffInit`。
- 可传入自定义 zone 配置，也可以传 `nullptr` 让底层走默认配置。

入参：

- `cfg`：输入参数，可为空。
  - 非空：按 `rtMemBuffCfg_t` 初始化 buffer zone
  - 为空：调用 `halBuffInit(nullptr)`

出参：

- 无直接出参

返回值：

- `RT_ERROR_NONE`：成功
- `RT_ERROR_DRV_REPEATED_INIT`：重复初始化
- `RT_ERROR_FEATURE_NOT_SUPPORT`：底层未提供 `halBuffInit`
- 其他错误：驱动返回值映射后的 Runtime 错误码

调用栈：

```text
rtMbufInit
  -> ApiMbuf::Instance()->MbufInit
  -> ApiImplMbuf::MbufInit
  -> NpuDriver::MbufInit
  -> halBuffInit
```

备注：

- 这个接口更像“buffer 子系统初始化”，不是给单个 `mbuf` 做初始化。

---

### 4.2 `MbufBuild`

函数原型：

```c++
virtual rtError_t MbufBuild(void * const buff, const uint64_t size, rtMbufPtr_t *mbufPtr) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufBuild(void *buff, const uint64_t size, rtMbufPtr_t *mbufPtr)
```

作用：

- 把一块现有 `buff` 包装成一个 `mbuf` 句柄。
- 相当于“已有内存 -> 构造 `mbuf` 头/描述符”。

入参：

- `buff`：输入，已有 buffer 地址
- `size`：输入，buffer 大小
- `mbufPtr`：输出，新生成的 `mbuf` 句柄

出参：

- `*mbufPtr`：构造出来的 `mbuf`

返回值：

- 成功返回 `RT_ERROR_NONE`
- 失败返回对应 Runtime 错误码

调用栈：

```text
rtMbufBuild
  -> ApiMbuf::MbufBuild
  -> ApiImplMbuf::MbufBuild
  -> NpuDriver::MbufBuild
  -> halMbufBuild
```

备注：

- 头文件注释说明 `buff` 应该是通过 `halBuffAlloc` / `halBuffAllocByPool` 体系申请出来的共享 buffer。
- 所以它不是“任意 malloc 出来的地址都一定能 build”。

---

### 4.3 `MbufAlloc`

函数原型：

```c++
virtual rtError_t MbufAlloc(rtMbufPtr_t * const mbufPtr, const uint64_t size) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufAlloc(rtMbufPtr_t *memBuf, uint64_t size)
```

作用：

- 直接申请一个新的 `mbuf`，同时由底层准备好对应的数据区。

入参：

- `mbufPtr`：输出参数，返回新申请的 `mbuf` 句柄
- `size`：输入，想申请的数据区大小，单位字节

出参：

- `*mbufPtr`：申请得到的 `mbuf`

返回值：

- 成功：`RT_ERROR_NONE`
- 失败：驱动映射错误码

调用栈：

```text
rtMbufAlloc
  -> ApiMbuf::MbufAlloc
  -> ApiImplMbuf::MbufAlloc
  -> NpuDriver::MbufAlloc
  -> halMbufAlloc
```

典型上层用法：

- `aclrtAllocBufImpl` 用它实现 ACL 对外的 `aclrtAllocBuf`
- `QueueProcessor::AllocMBufOnDevice` 先 `rtMbufAlloc`，再 `rtMbufGetBuffAddr` 取出真正的数据地址

---

### 4.4 `MbufAllocEx`

函数原型：

```c++
virtual rtError_t MbufAllocEx(rtMbufPtr_t * const mbufPtr, const uint64_t size,
    const uint64_t flag, const int32_t grpId) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufAllocEx(rtMbufPtr_t *memBuf, uint64_t size, uint64_t flag, int32_t grpId)
```

作用：

- 带扩展属性地申请 `mbuf`。
- 当前实现里主要分两类：
  - `NORMAL_MEM`：普通内存
  - `DVPP_MEM`：DVPP 内存

入参：

- `mbufPtr`：输出，新 `mbuf`
- `size`：输入，申请大小
- `flag`：输入，内存类型标记
- `grpId`：输入，组 ID

出参：

- `*mbufPtr`：申请得到的 `mbuf`

实现细节：

- `flag == NORMAL_MEM(0)` 时，实际还是走 `halMbufAlloc`
- `flag == DVPP_MEM(1)` 时，走 `halMbufAllocEx`
  - 对齐默认 `128`
  - 额外带上 `BUFF_SP_DVPP | BUFF_SP_HUGEPAGE_PRIOR`

调用栈：

```text
rtMbufAllocEx
  -> ApiMbuf::MbufAllocEx
  -> ApiImplMbuf::MbufAllocEx
  -> NpuDriver::MbufAllocEx
  -> halMbufAlloc / halMbufAllocEx
```

---

### 4.5 `MbufUnBuild`

函数原型：

```c++
virtual rtError_t MbufUnBuild(const rtMbufPtr_t mbufPtr, void ** const buff, uint64_t * const size) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufUnBuild(const rtMbufPtr_t mbufPtr, void **buff, uint64_t *size)
```

作用：

- 把 `mbuf` 句柄拆开，取回底层 buffer 地址和大小。
- 驱动日志里明确写着：`unBuild the head of mbufPtr, and free the head`
- 也就是会释放 `mbuf` 头部/句柄本身，但把底层 buffer 交还给调用方。

入参：

- `mbufPtr`：输入，要拆解的 `mbuf`
- `buff`：输出，返回底层 buffer 地址
- `size`：输出，返回 buffer 大小

出参：

- `*buff`：底层 buffer
- `*size`：buffer 大小

调用栈：

```text
rtMbufUnBuild
  -> ApiMbuf::MbufUnBuild
  -> ApiImplMbuf::MbufUnBuild
  -> NpuDriver::MbufUnBuild
  -> halMbufUnBuild
```

注意：

- 这个接口不是简单“查询属性”，而是“拆解并释放 mbuf 头”。

---

### 4.6 `MbufGet`

函数原型：

```c++
virtual rtError_t MbufGet(const rtMbufPtr_t mbufPtr, void * const buff, const uint64_t size) = 0;
```

对应外部 C 接口名不是 `rtMbufGet`，而是：

```c
rtError_t rtBuffGet(const rtMbufPtr_t mbufPtr, void *buff, const uint64_t size)
```

作用：

- 从 `mbuf` 取出数据到调用方提供的 `buff` 中。

入参：

- `mbufPtr`：输入，源 `mbuf`
- `buff`：输出缓冲区，接收拷出的数据
- `size`：输入，要读取/拷出的字节数

出参：

- `buff`：被填充

调用栈：

```text
rtBuffGet
  -> ApiMbuf::MbufGet
  -> ApiImplMbuf::MbufGet
  -> NpuDriver::MbufGet
  -> halBuffGet
```

---

### 4.7 `MbufPut`

函数原型：

```c++
virtual rtError_t MbufPut(const rtMbufPtr_t mbufPtr, void * const buff) = 0;
```

对应外部 C 接口名：

```c
rtError_t rtBuffPut(const rtMbufPtr_t mbufPtr, void *buff)
```

作用：

- 把外部 buffer 放回/写回到 `mbuf` 体系。

入参：

- `mbufPtr`：输入，目标 `mbuf`
- `buff`：输入，要放入/归还的 buffer

出参：

- 无

调用栈：

```text
rtBuffPut
  -> ApiMbuf::MbufPut
  -> ApiImplMbuf::MbufPut
  -> NpuDriver::MbufPut
  -> halBuffPut
```

说明：

- 从命名看它和 `MbufGet` 是成对的“取/还”接口。
- 当前代码里 `halBuffPut` 返回 `void`，说明驱动层把它设计成归还动作而不是严格的可失败事务。

---

### 4.8 `MbufFree`

函数原型：

```c++
virtual rtError_t MbufFree(const rtMbufPtr_t mbufPtr) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufFree(rtMbufPtr_t memBuf)
```

作用：

- 释放一个 `mbuf`。

入参：

- `mbufPtr`：输入，要释放的 `mbuf`

出参：

- 无

调用栈：

```text
rtMbufFree
  -> ApiMbuf::MbufFree
  -> ApiImplMbuf::MbufFree
  -> NpuDriver::MbufFree
  -> halMbufFree
```

典型上层用法：

- `aclrtFreeBufImpl`
- TDT/Queue 场景中，发送失败或回收时普遍调用它

---

### 4.9 `MbufSetDataLen`

函数原型：

```c++
virtual rtError_t MbufSetDataLen(const rtMbufPtr_t mbufPtr, const uint64_t len) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufSetDataLen(rtMbufPtr_t memBuf, uint64_t len)
```

作用：

- 设置 `mbuf` 当前“有效数据长度”。
- 一个 `mbuf` 可能总容量很大，但真正装了多少有效数据，要靠这个字段表达。

入参：

- `mbufPtr`：输入，目标 `mbuf`
- `len`：输入，有效数据长度

出参：

- 无

调用栈：

```text
rtMbufSetDataLen
  -> ApiMbuf::MbufSetDataLen
  -> ApiImplMbuf::MbufSetDataLen
  -> NpuDriver::MbufSetDataLen
  -> halMbufSetDataLen
```

注意：

- 逻辑上 `len` 应不大于 `MbufGetBuffSize` 返回的总大小。
- ACL 文档也明确强调这一点。

---

### 4.10 `MbufGetDataLen`

函数原型：

```c++
virtual rtError_t MbufGetDataLen(const rtMbufPtr_t mbufPtr, uint64_t *len) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufGetDataLen(rtMbufPtr_t memBuf, uint64_t *len)
```

作用：

- 读取当前 `mbuf` 的有效数据长度。

入参：

- `mbufPtr`：输入，目标 `mbuf`
- `len`：输出，有效数据长度

出参：

- `*len`：有效数据长度

调用栈：

```text
rtMbufGetDataLen
  -> ApiMbuf::MbufGetDataLen
  -> ApiImplMbuf::MbufGetDataLen
  -> NpuDriver::MbufGetDataLen
  -> halMbufGetDataLen
```

---

### 4.11 `MbufGetBuffAddr`

函数原型：

```c++
virtual rtError_t MbufGetBuffAddr(const rtMbufPtr_t mbufPtr, void ** const buf) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufGetBuffAddr(rtMbufPtr_t memBuf, void **buf)
```

作用：

- 取出 `mbuf` 对应的数据区首地址。

入参：

- `mbufPtr`：输入，目标 `mbuf`
- `buf`：输出，返回数据区地址

出参：

- `*buf`：数据区地址

调用栈：

```text
rtMbufGetBuffAddr
  -> ApiMbuf::MbufGetBuffAddr
  -> ApiImplMbuf::MbufGetBuffAddr
  -> NpuDriver::MbufGetBuffAddr
  -> halMbufGetBuffAddr
```

典型上层用法：

- `aclrtGetBufDataImpl`
- `QueueProcessor::AllocMBufOnDevice` 申请完 `mbuf` 后立即拿地址并填充内容

---

### 4.12 `MbufGetBuffSize`

函数原型：

```c++
virtual rtError_t MbufGetBuffSize(const rtMbufPtr_t mbufPtr, uint64_t * const totalSize) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufGetBuffSize(rtMbufPtr_t memBuf, uint64_t *totalSize)
```

作用：

- 获取 `mbuf` 数据区总容量。

入参：

- `mbufPtr`：输入，目标 `mbuf`
- `totalSize`：输出，总大小

出参：

- `*totalSize`：buffer 总大小

调用栈：

```text
rtMbufGetBuffSize
  -> ApiMbuf::MbufGetBuffSize
  -> ApiImplMbuf::MbufGetBuffSize
  -> NpuDriver::MbufGetBuffSize
  -> halMbufGetBuffSize
```

与 `MbufGetDataLen` 的区别：

- `BuffSize`：容量上限
- `DataLen`：当前有效载荷大小

---

### 4.13 `MbufGetPrivInfo`

函数原型：

```c++
virtual rtError_t MbufGetPrivInfo(const rtMbufPtr_t mbufPtr, void ** const priv, uint64_t * const size) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufGetPrivInfo(rtMbufPtr_t memBuf, void **priv, uint64_t *size)
```

作用：

- 取出 `mbuf` 私有用户数据区的地址和大小。

入参：

- `mbufPtr`：输入，目标 `mbuf`
- `priv`：输出，私有区地址
- `size`：输出，私有区大小

出参：

- `*priv`：私有区地址
- `*size`：私有区大小

调用栈：

```text
rtMbufGetPrivInfo
  -> ApiMbuf::MbufGetPrivInfo
  -> ApiImplMbuf::MbufGetPrivInfo
  -> NpuDriver::MbufGetPrivInfo
  -> halMbufGetPrivInfo
```

上层典型用法：

- `aclrtGetBufUserDataImpl`
- `aclrtSetBufUserDataImpl`

额外说明：

- ACL 侧注释写了“当前默认 private data area size 是 96B”，所以这个私有区常被当作小块用户元数据区使用。

---

### 4.14 `MbufCopyBufRef`

函数原型：

```c++
virtual rtError_t MbufCopyBufRef(const rtMbufPtr_t mbufPtr, rtMbufPtr_t * const newMbufPtr) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufCopyBufRef(rtMbufPtr_t memBuf, rtMbufPtr_t *newMemBuf)
```

作用：

- 复制 `mbuf` 的“数据区引用”，生成一个新的 `mbuf` 头，但指向同一份底层数据区。

入参：

- `mbufPtr`：输入，源 `mbuf`
- `newMbufPtr`：输出，新 `mbuf`

出参：

- `*newMbufPtr`：新建的引用型 `mbuf`

调用栈：

```text
rtMbufCopyBufRef
  -> ApiMbuf::MbufCopyBufRef
  -> ApiImplMbuf::MbufCopyBufRef
  -> NpuDriver::MbufCopyBufRef
  -> halMbufCopyRef
```

说明：

- ACL 头文件对它的描述最清楚：创建一个新的 buf header，指向同一块 data area。
- 所以这是“浅拷贝引用”，不是拷贝数据内容。

---

### 4.15 `MbufChainAppend`

函数原型：

```c++
virtual rtError_t MbufChainAppend(const rtMbufPtr_t memBufChainHead, rtMbufPtr_t memBuf) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufChainAppend(rtMbufPtr_t memBufChainHead, rtMbufPtr_t memBuf)
```

作用：

- 把一个 `mbuf` 追加到某个 `mbuf chain` 的尾部。

入参：

- `memBufChainHead`：输入/输入输出，链表头
- `memBuf`：输入，要追加的 `mbuf`

出参：

- 无显式出参，但链关系发生变化

调用栈：

```text
rtMbufChainAppend
  -> ApiMbuf::MbufChainAppend
  -> ApiImplMbuf::MbufChainAppend
  -> NpuDriver::MbufChainAppend
  -> halMbufChainAppend
```

---

### 4.16 `MbufChainGetMbufNum`

函数原型：

```c++
virtual rtError_t MbufChainGetMbufNum(const rtMbufPtr_t memBufChainHead, uint32_t *num) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufChainGetMbufNum(rtMbufPtr_t memBufChainHead, uint32_t *num)
```

作用：

- 获取某个 `mbuf chain` 中一共有多少个 `mbuf` 节点。

入参：

- `memBufChainHead`：输入，链头
- `num`：输出，节点个数

出参：

- `*num`：节点数

调用栈：

```text
rtMbufChainGetMbufNum
  -> ApiMbuf::MbufChainGetMbufNum
  -> ApiImplMbuf::MbufChainGetMbufNum
  -> NpuDriver::MbufChainGetMbufNum
  -> halMbufChainGetMbufNum
```

---

### 4.17 `MbufChainGetMbuf`

函数原型：

```c++
virtual rtError_t MbufChainGetMbuf(const rtMbufPtr_t memBufChainHead, const uint32_t index,
    rtMbufPtr_t * const memBuf) = 0;
```

对应外部 C 接口：

```c
rtError_t rtMbufChainGetMbuf(rtMbufPtr_t memBufChainHead, uint32_t index, rtMbufPtr_t *memBuf)
```

作用：

- 按索引获取链上的某个 `mbuf` 节点。

入参：

- `memBufChainHead`：输入，链头
- `index`：输入，要获取的节点索引
- `memBuf`：输出，返回该节点

出参：

- `*memBuf`：链上第 `index` 个 `mbuf`

调用栈：

```text
rtMbufChainGetMbuf
  -> ApiMbuf::MbufChainGetMbuf
  -> ApiImplMbuf::MbufChainGetMbuf
  -> NpuDriver::MbufChainGetMbuf
  -> halMbufChainGetMbuf
```

---

## 5. 这组接口在上层是怎么被使用的

### 5.1 ACL 对外内存 Buffer API

ACL 层对外暴露的是 `aclrtMbuf`，本质也是一个 `void *` 句柄。

典型映射关系：

- `aclrtAllocBuf` -> `rtMbufAlloc`
- `aclrtFreeBuf` -> `rtMbufFree`
- `aclrtGetBufData` -> `rtMbufGetBuffAddr` + `rtMbufGetBuffSize`
- `aclrtGetBufDataLen` -> `rtMbufGetDataLen`
- `aclrtSetBufDataLen` -> `rtMbufSetDataLen`
- `aclrtGetBufUserData` / `aclrtSetBufUserData` -> `rtMbufGetPrivInfo`
- `aclrtCopyBufRef` -> `rtMbufCopyBufRef`
- `aclrtAppendBufChain` -> `rtMbufChainAppend`

这说明对 ACL 用户来说，`mbuf` 是一个“带 payload、长度、用户私有区、链式组织能力”的共享 Buffer 对象。

### 5.2 Queue/TDT 场景

`src/acl/acl_tdt_queue/queue_process.cpp` 中有非常典型的用法：

1. `rtMbufAlloc(mBuf, size)` 申请 `mbuf`
2. `rtMbufGetBuffAddr(*mBuf, devPtr)` 取设备侧数据区地址
3. 往这块地址里填消息结构
4. `rtMemQueueEnQueue(..., mBuf)` 把 `mbuf` 投递到内存队列
5. 出错或使用完后 `rtMbufFree(mBuf)`

这进一步说明：

- `mbuf` 很适合做“队列消息载体”
- 数据区负责承载消息内容
- 句柄本身负责承载元数据、生命周期和队列/链关系

## 6. 一个容易混淆但很重要的点

### 6.1 `mbuf` 句柄和数据地址不是一回事

很多初学者最容易混淆这两个概念：

- `rtMbufPtr_t`：`mbuf` 句柄
- `void *dataPtr`：`mbuf` 内部数据区地址

通常流程是：

```text
rtMbufAlloc -> 拿到 mbuf 句柄
rtMbufGetBuffAddr -> 从句柄中取出真正可读写的数据地址
```

所以不要把 `rtMbufPtr_t` 直接当作 payload 地址去读写。

### 6.2 `BuffSize` 和 `DataLen` 不是一回事

- `rtMbufGetBuffSize`：总容量
- `rtMbufGetDataLen`：当前有效数据长度

例如一个 4096B 的 `mbuf`，你只写了 128B 有效内容，那么：

- `BuffSize = 4096`
- `DataLen = 128`

### 6.3 `CopyBufRef` 不是深拷贝

- 它复制的是“引用/头部”
- 不是把底层数据重新拷一份

如果两个 `mbuf` 指向同一片 data area，修改数据区可能互相可见，这点要格外小心。

## 7. 关键源码位置

- 抽象接口定义：
  - [`src/runtime/core/src/api/api_mbuf.hpp`](/root/target_renew/runtime/src/runtime/core/src/api/api_mbuf.hpp)
- C 导出接口：
  - [`src/runtime/core/src/api/api_c_mbuf.cc`](/root/target_renew/runtime/src/runtime/core/src/api/api_c_mbuf.cc)
- `ApiMbuf::Instance()`：
  - [`src/runtime/core/src/api/api.cc`](/root/target_renew/runtime/src/runtime/core/src/api/api.cc)
- 默认实现：
  - [`src/runtime/core/src/api_impl/api_impl_mbuf.cc`](/root/target_renew/runtime/src/runtime/core/src/api_impl/api_impl_mbuf.cc)
- 驱动层实现：
  - [`src/runtime/core/src/drv/npu_driver_queue.cc`](/root/target_renew/runtime/src/runtime/core/src/drv/npu_driver_queue.cc)
- 对外头文件与类型定义：
  - [`pkg_inc/runtime/runtime/rt_mem_queue.h`](/root/target_renew/runtime/pkg_inc/runtime/runtime/rt_mem_queue.h)
- ACL 上层封装：
  - [`src/acl/aclrt_impl/memory.cpp`](/root/target_renew/runtime/src/acl/aclrt_impl/memory.cpp)
- TDT/Queue 典型调用：
  - [`src/acl/acl_tdt_queue/queue_process.cpp`](/root/target_renew/runtime/src/acl/acl_tdt_queue/queue_process.cpp)

## 8. 一句话总结

`ApiMbuf` 这组接口本质上是在 Runtime 中抽象了一套“带元数据、带有效长度、带私有区、可链式组织、可进入内存队列”的 Buffer 句柄体系；`mbuf` 不等于裸内存，而是“内存块 + 描述头 + 生命周期管理 + 队列/链能力”的组合对象。
