# aclrtMemHandleType

```
typedef enum aclrtMemHandleType {
    ACL_MEM_HANDLE_TYPE_NONE = 0,
    ACL_MEM_HANDLE_TYPE_POSIX = 1,
} aclrtMemHandleType;
```

| 枚举项 | 说明 |
| --- | --- |
| ACL_MEM_HANDLE_TYPE_NONE| 非特殊类型。 |
| ACL_MEM_HANDLE_TYPE_POSIX| 表示内存可以通过 POSIX 文件描述符导出内存（建议仅在 POSIX 系统中配置该属性）。 |
