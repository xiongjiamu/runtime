# aclRtMemPoolAttr

```
typedef enum ACL_RtMemPoolAttr{
    ACL_RT_MEM_POOL_REUSE_FOLLOW_EVENT_DEPENDENCIES = 0x1,
    ACL_RT_MEM_POOL_REUSE_ALLOW_OPPORTUNISTIC = 0x2,
    ACL_RT_MEM_POOL_REUSE_ALLOW_INTERNAL_DEPENDENCIES = 0x3,
    ACL_RT_MEM_POOL_ATTR_RELEASE_THRESHOLD = 0x4,
    ACL_RT_MEM_POOL_ATTR_RESERVED_MEM_CURRENT = 0x5,
    ACL_RT_MEM_POOL_ATTR_RESERVED_MEM_HIGH = 0x6,
    ACL_RT_MEM_POOL_ATTR_USED_MEM_CURRENT = 0x7,
    ACL_RT_MEM_POOL_ATTR_USED_MEM_HIGH = 0x8
} aclRtMemPoolAttr;
```

| 枚举项 | 对应类型 | 说明 |
| --- | --- | --- |
| ACL_RT_MEM_POOL_REUSE_FOLLOW_EVENT_DEPENDENCIES | uint32_t | 事件依赖内存复用特性开关：该属性设置为 1 时表示打开内存池事件依赖内存复用特性，该特性通过识别用户插入的流间依赖（Event）来识别可在流间复用的内存，并保证复用成功；该属性设置为 0 时表示关闭该特性。|
| ACL_RT_MEM_POOL_REUSE_ALLOW_OPPORTUNISTIC | uint32_t | 机会主义内存复用特性开关：该属性设置为 1 时表示打开内存池机会主义内存复用特性，该特性会尽可能复用一切可以复用的内存，但不保证内存复用一定成功。当内存复用失败时，程序会报错停止；该属性设置为 0 时表示关闭该特性。 |
| ACL_RT_MEM_POOL_REUSE_ALLOW_INTERNAL_DEPENDENCIES | uint32_t | 隐式依赖内存复用特性开关：该属性设置为 1 时表示打开内存池隐式依赖内存复用特性，该特性会尽可能复用一切可以复用的内存，并插入同步等待来确保前一个使用该部分内存的任务结束，以此确保复用成功；该属性设置为 0 时表示关闭该特性。 |
| ACL_RT_MEM_POOL_ATTR_RELEASE_THRESHOLD | uint64_t | 内存池在尝试将多余内存归还给操作系统时要保留的字节数。当池持有的空闲内存超过此阈值时，在下一次流/事件/上下文同步时会尝试释放多余内存。默认为 0。|
| ACL_RT_MEM_POOL_ATTR_RESERVED_MEM_CURRENT | uint64_t | 当前内存池当前申请的内存总量，该属性不可写入。 |
| ACL_RT_MEM_POOL_ATTR_RESERVED_MEM_HIGH | uint64_t| 内存池申请的内存量的内存总量的历史峰值，写入该属性时只能写入 0。 |
| ACL_RT_MEM_POOL_ATTR_USED_MEM_CURRENT | uint64_t| 内存池当前实际正在使用的内存总量，该属性不可写入。 |
| ACL_RT_MEM_POOL_ATTR_USED_MEM_HIGH | uint64_t | 内存池当前实际正在使用的内存总量历史峰值，写入该属性时只能写入 0。 |

当 ACL_RT_MEM_POOL_REUSE_FOLLOW_EVENT_DEPENDENCIES, ACL_RT_MEM_POOL_REUSE_ALLOW_OPPORTUNISTIC, ACL_RT_MEM_POOL_REUSE_ALLOW_INTERNAL_DEPENDENCIES 等特性均为打开状态时，内存复用会按照以下优先级执行：

1. 尝试在流内进行复用。
2. 尝试 ACL_RT_MEM_POOL_REUSE_FOLLOW_EVENT_DEPENDENCIES 特性进行复用。
3. 尝试 ACL_RT_MEM_POOL_REUSE_ALLOW_OPPORTUNISTIC 特性进行复用。
4. 尝试 ACL_RT_MEM_POOL_REUSE_ALLOW_INTERNAL_DEPENDENCIES 特性进行复用。

当某一个特性复用成功时，程序会直接以该特性复用结果为准，不再进行后续的复用判定。