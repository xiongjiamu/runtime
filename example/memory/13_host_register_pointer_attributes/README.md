## 13_host_register_pointer_attributes

## 描述
本样例展示了如何对用户申请的Host内存执行 `aclrtHostRegister` 注册，并通过 `aclrtPointerGetAttributes` 查询地址属性，随后使用该Host地址完成同步 H2D / D2H 内存拷贝。

样例已扩展为多测试点模式，便于覆盖更多场景并作为联调检查工具使用。

## 支持的产品型号
- Atlas A3 训练系列产品/Atlas A3 推理系列产品
- Atlas A2 训练系列产品/Atlas A2 推理系列产品

## 编译运行
环境安装详情以及运行详情请见example目录下的[README](../../README.md)。

## CANN RUNTIME API
在该Sample中，涉及的关键功能点及其关键接口，如下所示：

- 初始化
    - 调用 `aclInit` 接口初始化 AscendCL 配置。
    - 调用 `aclFinalize` 接口完成 AscendCL 去初始化。
- Device管理
    - 调用 `aclrtSetDevice` 接口指定当前使用的 Device。
    - 调用 `aclrtResetDeviceForce` 接口强制复位 Device 并回收资源。
- 内存管理
    - 使用 `posix_memalign` 申请 4K 对齐的 Host 内存。
    - 调用 `aclrtHostRegister` 接口注册 Host 内存。
    - 调用 `aclrtHostUnregister` 接口取消注册 Host 内存。
    - 调用 `aclrtMalloc` 接口申请 Device 内存。
    - 调用 `aclrtFree` 接口释放 Device 内存。
- 属性查询
    - 调用 `aclrtPointerGetAttributes` 接口获取 Host 地址属性。
- 数据传输
    - 调用 `aclrtMemcpy` 接口执行 H2D / D2H 同步内存拷贝。

## 覆盖的测试点

- 未注册 Host 内存的属性查询
- 未注册 Host 内存范围内偏移地址的属性查询
- 已注册 Host 内存的属性查询
- 已注册 Host 内存范围内偏移地址的属性查询
- 已注册 Host 内存的 `location.id/pageSize` 合法性检查
- 已注册 Host 内存的多次查询一致性检查
- Device 内存的属性查询
- Device 内存的 `pageSize` 合法性检查
- Device 内存的多次查询一致性检查
- 已注册 Host 内存的 H2D / D2H 同步拷贝
- Host 内存反注册后的属性回查
- Host 内存反注册后范围内偏移地址的属性回查
- Host 内存反注册后的多次查询一致性检查

## 日志关键字

样例中的每条关键日志都以固定关键字开头，便于过滤：

- `CASE_INIT`
- `CASE_ALLOC`
- `CASE_ATTR_BEFORE_REGISTER`
- `CASE_ATTR_BEFORE_REGISTER_SUBPTR`
- `CASE_REGISTER`
- `CASE_ATTR_AFTER_REGISTER`
- `CASE_ATTR_AFTER_REGISTER_SUBPTR`
- `CASE_REPEAT_QUERY_REGISTERED_HOST`
- `CASE_MEMCPY`
- `CASE_ATTR_DEVICE_MEMORY`
- `CASE_REPEAT_QUERY_DEVICE`
- `CASE_UNREGISTER`
- `CASE_ATTR_AFTER_UNREGISTER`
- `CASE_ATTR_AFTER_UNREGISTER_SUBPTR`
- `CASE_REPEAT_QUERY_UNREGISTERED_HOST`
- `CASE_SUMMARY`

建议过滤方式示例：

```bash
./build/main | grep '^CASE_'
```

## 说明

- `aclrtHostRegister` 注册的是已有 Host 地址范围，不负责分配内存。
- 样例中使用 `posix_memalign` 申请 4K 对齐地址，便于满足注册接口对地址对齐的要求。
- `aclrtPointerGetAttributes` 返回的 `location.type` 用于观测该地址是否已被识别为 Host 类型。
- `CASE_SUMMARY|PASS|...` 表示样例内所有测试点执行通过。

## 已知issue

暂无
