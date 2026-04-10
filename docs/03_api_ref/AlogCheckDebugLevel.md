# AlogCheckDebugLevel

## 产品支持情况


| 产品 | 是否支持 |
| --- | --- |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 函数功能

>![](public_sys-resources/icon-notice.gif) **须知：** 
>该接口将在后续版本中废弃，不建议用户使用，以防止引发兼容性问题。

用于校验调测日志级别。

## 函数原型

```
int32_t AlogCheckDebugLevel(uint32_t moduleId, int32_t level)
```

## 参数说明


| 参数 | 输入/输出 | 说明 |
| --- | --- | --- |
| moduleId | 输入 | 模块ID，枚举值请参见[数据类型定义](数据类型定义.md)。 |
| level | 输入 | 日志级别，宏定义请参见[数据类型定义](数据类型定义.md)。 |

## 返回值

返回调测日志级别校验结果。

1：级别校验通过

0：级别校验不通过

## 调用示例

```
if(AlogCheckDebugLevel(SLOG, DLOG_INFO) == 1) {
    AlogRecord(SLOG, DLOG_TYPE_DEBUG, DLOG_INFO, "test debug log");
}
```

