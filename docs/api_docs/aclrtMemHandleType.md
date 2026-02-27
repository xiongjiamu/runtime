# aclrtMemHandleType

```
typedef enum aclrtMemHandleType {
    ACL_MEM_HANDLE_TYPE_NONE = 0,
    ACL_MEM_HANDLE_TYPE_POSIX = 1,
} aclrtMemHandleType;
```

| 枚举项 | 说明 |
| --- | --- |
| ACL_MEM_HANDLE_TYPE_NONE| 非特殊类型 |
| ACL_MEM_HANDLE_TYPE_POSIX| POSIX 类型，允许通过 POSIX 文件描述符导出内存（仅 POSIX 系统支持） |