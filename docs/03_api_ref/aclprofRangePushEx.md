# aclprofRangePushEx

## 产品支持情况


| 产品 | 是否支持 |
| --- | --- |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 功能说明

在Torch场景下，msproftx上报Tensor信息。

调用此接口后，Profiling判断messageType为MESSAGE\_TYPE\_TENSOR\_INFO时，缓存Tensor信息。

## 函数原型

```
aclError aclprofRangePushEx(aclprofEventAttributes *attr)
```

## 参数说明


| 参数名 | 输入/输出 | 说明 |
| --- | --- | --- |
| attr | 输入 | 需要上报的Tensor信息，结构体详见[aclprofEventAttributes](aclprofEventAttributes.md)。 |

## 返回值说明

返回0表示成功，返回其他值表示失败，请参见[aclError](aclError.md)。

## 约束说明

与[aclprofRangePop](aclprofRangePop.md)接口配对使用，先调用aclprofRangePushEx接口再调用aclprofRangePop接口。

