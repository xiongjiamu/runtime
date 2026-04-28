
## 需求背景

### 提供对标cudaGetSymbolAddress等API的aclrt接口

1、通过__cudaResgisterFatBinary将设备二进制加载进当前上下文

2、通过__cudaRegisterVar记录映射信息，建立fatbinHandle，hostSymbol指针，deviceSymbolName，deviceSymbolAddr，deviceSymbolSize对应关系
- lazy load时，在正式加载时更新deviceSymbolAddr

3、当用户调用cudaMemcpyToSymbol或cudaGetSymbolAddress，运行时 根据__cudaRegisterVar注册的信息，找到设备端变量的实际地址，进行数据传输 或 取址

4、对标cuda api
```c
__host__ cudaError_t cudaGetSymbolAddress(void **devPtr, const void *symbol)
查找与 CUDA 符号关联的地址。

参数
devPtr
- 返回与符号关联的设备指针
symbol
- 设备符号地址

返回值
cudaSuccess, cudaErrorInvalidSymbol, cudaErrorNoKernelImageForDevice

描述
返回 * devPtr 中符号 symbol 在设备上的地址。symbol 是一个位于全局或常量内存空间中的变量。如果找不到 symbol，或者 symbol 未在全局或常量内存空间中声明，则返回错误。
```

```C
__host__ cudaError_t cudaGetSymbolSize(size_t *size, const void *symbol)
获取与 CUDA symbol关联的对象大小。

参数
size - 与该符号关联的对象大小
symbol - 设备端符号地址

返回值
cudaSuccess, cudaErrorInvalidSymbol, cudaErrorNoKernelImageForDevice
描述
通过指针 *size 返回符号 symbol 的大小。symbol 是一个位于全局内存或常量内存空间中的变量。如果无法找到该符号，或者该符号未在全局内存或常量内存空间中声明，则 *size 的值保持不变，并返回错误 cudaErrorInvalidSymbol。
```

```C
__host__ cudaError_t cudaMemcpyFromSymbol(void *dst, const void *symbol, size_t count, size_t offset, cudaMemcpyKind kind)
从设备上给定的符号处复制数据。
参数
dst - 目标内存地址
symbol - 设备符号地址
count - 待复制的字节数
offset - 相对于符号起始位置的字节偏移量
kind - 传输类型
返回值：cudaSuccess, cudaErrorInvalidValue, cudaErrorInvalidSymbol, cudaErrorInvalidMemcpyDirection, cudaErrorNoKernelImageForDevice
描述
将从符号 `symbol` 的起始位置偏移 `offset` 字节处的内存区域（共 `count` 字节）复制到由 `dst` 指向的内存区域。这两个内存区域不得重叠。`symbol` 必须是位于全局内存空间或常量内存空间中的变量。`kind` 参数可以是 cudaMemcpyDeviceToHost、cudaMemcpyDeviceToDevice 或 cudaMemcpyDefault 之一。建议传入 cudaMemcpyDefault，在这种情况下，系统将根据指针值自动推断传输类型。不过，仅在支持统一虚拟寻址（Unified Virtual Addressing）的系统上才允许使用 cudaMemcpyDefault。
```

```C
__host__ cudaError_t cudaMemcpyFromSymbolAsync(void *dst, const void *symbol, size_t count, size_t offset, cudaMemcpyKind kind, cudaStream_t stream) 
```

```C
__host__ cudaError_t cudaMemcpyToSymbol(const void *symbol, const void *src, size_t count, size_t offset, cudaMemcpyKind kind) 
参数
symbol - 设备符号地址
src - 源内存地址
count - 待复制的字节数
offset - 相对于符号起始位置的字节偏移量
kind - 传输类型

此函数将从 `src` 指向的内存区域复制 `bytes` 字节数据，至从符号 `symbol` 的起始位置偏移 `offset` 字节处的内存区域。这两个内存区域不得重叠。`symbol` 必须是一个位于全局内存空间或常量内存空间中的变量。`kind` 参数可取值为 `cudaMemcpyHostToDevice`、`cudaMemcpyDeviceToDevice` 或 `cudaMemcpyDefault`。建议传入 `cudaMemcpyDefault`，在此情况下，传输类型将根据指针值自动推断。不过，仅在支持统一虚拟寻址（Unified Virtual Addressing）的系统上才允许使用 `cudaMemcpyDefault`。
```

```C
__host__ cudaError_t cudaMemcpyToSymbolAsync(const void *symbol, const void *src, size_t count, size_t offset, cudaMemcpyKind kind, cudaStream_t stream)
```

## 需求功能

### 新增aclrt接口：
```C
aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr)
host符号指针（host侧的影子变量的指针） 和设备地址（device侧的变量地址，当前device，不能跨device使用）的转换
  
aclError aclrtGetSymbolSize(const void *symbol, size_t *size)
跟host符号指针 关联的设备内存大小

aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind)

aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax, const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream)

aclError aclrtMemcpyToSymbol(const void *symbol, const void *src, size_t count, size_t offset, aclrtMemcpyKind kind)

aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream)
```

### pkg_inc接口：
仓间接口rtRegisterVariable，不开放acl接口
```C
void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName, size_t size, uint32_t flags, void *reserve)
flags: bit0 ext; bit1 global
```

### runtime建立符号表

维护{hostVar, {binHandle, deviceSymbolName, deviceSymbolOffset, deviceSymbolSize, ...}}的map：
- 增加：rtRegisterVariable注册
- 删除：隐式加载/自动加载的binary无法再程序运行期间显示卸载，在程序终止时被自动卸载
- 查找：aclrtGetSymbolAddress、aclrtGetSymbolSize、aclrtMemcpyFromSymbol、aclrtMemcpyFromSymbol、aclrtMemcpyToSymbol
	- deviceSymbolAddr = baseAddrAlign_[device_id] + deviceSymbolOffset

