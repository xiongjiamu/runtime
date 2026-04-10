# aclprofStr2Id

## 产品支持情况


| 产品 | 是否支持 |
| --- | --- |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 功能说明

msproftx用于将字符串转化为哈希ID。

## 函数原型

```
uint64_t aclprofStr2Id(const char *message)
```

## 参数说明


| 参数名 | 输入/输出 | 说明 |
| --- | --- | --- |
| message | 输入 | 字符信息，例如算子名。 |

## 返回值说明

返回哈希ID，如果是uint64\_t类型的最大值则表示失败，其他表示成功。

## 约束说明

与[aclprofRangePushEx](aclprofRangePushEx.md)和[aclprofRangePop](aclprofRangePop.md)接口配合使用，在[aclprofRangePushEx](aclprofRangePushEx.md)接口调用之前调用。

