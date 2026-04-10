# aclmdlRIEventResetTaskParams

```
typedef struct aclmdlRIEventResetTaskParams {
    aclrtEvent event;
    uint64_t eventFlag;
} aclmdlRIEventResetTaskParams;
```


| 成员名称 | 描述 |
| --- | --- |
| event | 指定Event。类型定义请参见[aclrtEvent](aclrtEvent.md)。 |
| eventFlag | Event flag。请参见[aclrtCreateEventExWithFlag](aclrtCreateEventExWithFlag.md)中的flag说明。 |

