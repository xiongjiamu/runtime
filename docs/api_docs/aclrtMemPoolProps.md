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
| allocType | 内存池中内存分配的类型，类型为 [aclrtMemAllocationType](aclrtMemAllocationType.md)。|
| handleType | 内存池中内存 Handle 的类型，类型为 [aclrtMemHandleType](aclrtMemHandleType.md)。 |
| location | 内存中内存的位置，类型为 [aclrtMemLocation](aclrtMemLocation.md)。 |
| maxSize | 内存池的大小。 |
| reserved | 保留字段，当前必须为全 0 字符串。 |