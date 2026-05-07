# 26. C++ API Routines

本章节描述 acl_rt_api.h 头文件中的 C++ 扩展接口。acl_rt_api.h 是 acl_rt.h 的 C++ 扩展头文件，包含 acl_rt.h 中的所有接口，并提供了类型安全的 C++ 重载和模板封装接口。

C++ API 主要用于以下场景：

- **类型安全的内存操作**：通过模板接口提供类型安全的内存分配和拷贝，减少 void* 指针转换导致的潜在错误
- **简化指针管理**：模板接口自动处理指针类型转换，降低开发复杂度

## 接口列表

### 函数重载接口

| 接口名称 | 功能说明 |
| --- | --- |
| aclrtSynchronizeDevice | 阻塞当前线程直到 Device 完成运算，支持超时设置 |
| aclrtSynchronizeStream | 阻塞当前线程直到 Stream 中所有任务完成，支持超时设置 |
| aclrtSynchronizeEvent | 阻塞当前线程直到 Event 捕获的所有任务完成，支持超时设置 |
| aclrtStreamWaitEvent | 阻塞指定 Stream 运行直到 Event 完成，支持超时设置 |
| aclrtCreateStream | 创建 Stream，支持优先级和标志配置 |
| aclrtCreateEvent | 创建 Event，支持标志配置 |
| aclrtSetOpExecuteTimeOut | 设置算子执行超时时间，返回实际超时时间 |

### C++ 模板封装接口

| 接口名称 | 功能说明 |
| --- | --- |
| aclrtMalloc | 在 Device 上分配内存，支持类型安全的模板封装（2 个重载） |
| aclrtMallocHost | 申请 Host 锁页内存，支持类型安全的模板封装 |
| aclrtMemcpy | 实现内存复制，支持类型安全的模板封装 |
| aclrtMemcpyAsync | 实现异步内存复制，支持类型安全的模板封装 |
| aclrtMemcpy2d | 实现二维内存复制，支持类型安全的模板封装 |
| aclrtMemcpy2dAsync | 实现异步二维内存复制，支持类型安全的模板封装 |
| aclrtMemcpyBatch | 实现批量内存复制，支持类型安全的模板封装（4 个重载） |
| aclrtMemcpyBatchAsync | 实现异步批量内存复制，支持类型安全的模板封装（6 个重载） |
| aclrtPointerGetAttributes | 获取指针属性信息，支持类型安全的模板封装 |
| aclrtHostRegister | 注册 Host 内存，支持类型安全的模板封装（2 个重载） |
| aclrtHostGetDevicePointer | 获取注册内存的 Device 指针，支持类型安全的模板封装 |
| aclrtHostUnregister | 取消注册 Host 内存，支持类型安全的模板封装 |
| aclrtMemAllocManaged | 分配统一内存，支持类型安全的模板封装 |
| aclrtMemManagedPrefetchAsync | 异步预取统一内存数据，支持类型安全的模板封装（2 个重载） |