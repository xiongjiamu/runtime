# aclmdlRIEventResetTaskParams

```
typedef struct aclmdlRIEventResetTaskParams {
    aclrtEvent event;
    uint64_t eventFlag;
} aclmdlRIEventResetTaskParams;
```

| 成员名称 | 描述 |
| --- | --- |
| event | Event句柄，类型为 [aclrtEvent](aclrtEvent.md)。|
| eventFlag | 创建Event时选择的Flag。|
