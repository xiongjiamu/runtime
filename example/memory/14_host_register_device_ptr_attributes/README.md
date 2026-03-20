## 14_host_register_device_ptr_attributes

## 描述
本样例专门用于观测 `aclrtHostRegister` 返回的 device-visible 指针传给 `aclrtPointerGetAttributes` 后的行为。

样例不会预先写死该 device-visible 指针的属性断言，而是将以下信息原样打印出来：

- `aclrtPointerGetAttributes` 返回码
- `location.type`
- `location.id`
- `pageSize`

该样例适合用于联调和问题定位，帮助判断：

- `hostPtr` 传给 `aclrtPointerGetAttributes` 的行为
- `aclrtHostRegister` 返回的 `deviceVisibleHostPtr` 传给 `aclrtPointerGetAttributes` 的行为
- `aclrtHostUnregister` 之后再次查询这两个地址时的行为

## 支持的产品型号
- Atlas A3 训练系列产品/Atlas A3 推理系列产品
- Atlas A2 训练系列产品/Atlas A2 推理系列产品

## 编译运行
环境安装详情以及运行详情请见example目录下的[README](../../README.md)。

## 日志关键字

关键日志均以固定关键字开头，便于过滤：

- `CASE_INIT`
- `CASE_ALLOC`
- `CASE_REGISTER`
- `CASE_QUERY_HOST_PTR`
- `CASE_QUERY_DEVICE_VISIBLE_PTR`
- `CASE_UNREGISTER`
- `CASE_QUERY_HOST_PTR_AFTER_UNREGISTER`
- `CASE_QUERY_DEVICE_VISIBLE_PTR_AFTER_UNREGISTER`
- `CASE_SUMMARY`

建议过滤方式：

```bash
./build/main | grep '^CASE_'
```

## 说明

- `aclrtHostRegister` 返回的 `deviceVisibleHostPtr` 是观测对象，不建议在该样例中将其直接用于内存复制。
- 本样例的目标是“观察返回码和属性结果”，而不是预设某一种唯一正确行为。

## 已知issue

暂无
