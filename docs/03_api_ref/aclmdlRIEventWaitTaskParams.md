# aclmdlRIEventWaitTaskParams

```
typedef struct aclmdlRIEventWaitTaskParams {
    aclrtEvent event;
    uint64_t eventFlag;
} aclmdlRIEventWaitTaskParams;
```

| 成员名称 | 描述 |
| --- | --- |
| event | Event句柄，类型为 [aclrtEvent](aclrtEvent.md)。|
| eventFlag | 创建Event时选择的Flag。|
