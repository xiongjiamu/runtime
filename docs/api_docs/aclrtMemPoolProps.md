# aclrtMemPoolProps

```
typedef struct {
    aclrtMemAllocationType allocType;
    aclrtMemHandleType handleType;
    aclrtMemLocation location;
    size_t maxSize;
    unsigned char reserved[32];
} aclrtMemPoolProps;
```

| 成员名称 | 描述 |
| --- | --- |
| [aclrtMemAllocationType](aclrtMemAllocationType.md) | 内存池中内存分配的类型 |
| [handleType](aclrtMemHandleType.md) | 内存池中内存 Handle 的类型 |
| [location](aclrtMemLocation.md) | 内存中内存的位置 |
| maxSize | 内存池的大小 |
| reserved | 保留字段，当前必须为全 0 字符串 |