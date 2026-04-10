# aclmdlRIValueWaitTaskParams

```
typedef struct aclmdlRIValueWaitTaskParams {
    void *devAddr;
    uint64_t value;
    uint32_t flag;
} aclmdlRIValueWaitTaskParams;
```


| 成员名称 | 描述 |
| --- | --- |
| devAddr | Device侧内存地址。<br>devAddr的有效内存位宽为64bit。 |
| value | 需与内存中的数据作比较的值。 |
| flag | 比较的方式，等满足条件后解除阻塞。取值请参见[aclrtValueWait](aclrtValueWait.md)中的说明。 |

