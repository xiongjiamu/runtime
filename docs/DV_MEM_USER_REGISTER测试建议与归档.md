# DV_MEM_USER_REGISTER测试建议与归档

## 1. 背景

本次修改适配驱动 `drvMemGetAttribute` 新增返回类型 `DV_MEM_USER_REGISTER`。

该类型表示：

- 用户侧通过 `malloc` 等方式申请的 host 内存
- 该内存已经通过 `halHostRegister` 完成注册

Runtime 侧适配目标如下：

- `rtPointerGetAttributes` 将其识别为 `RT_MEMORY_TYPE_USER`
- `rtPointerGetAttributes` 将其位置识别为 `RT_MEMORY_LOC_HOST`
- `rtsPointerGetAttributes` / `aclrtPointerGetAttributes` 将其位置识别为 `HOST`

本次修改不是新增用户可见接口，而是增强 Runtime 对驱动新增内存类型的识别能力。

## 2. 修改点结论

代码改动的核心结论如下：

- `PointerGetAttributes` 需要单独识别 `DV_MEM_USER_REGISTER`
- `PtrGetAttributes` 需要单独识别 `DV_MEM_USER_REGISTER`
- 该类型的语义应归类为 Host 侧已注册用户内存
- 该类型不应继续依赖 `IsRegisteredMemory(ptr)` 做旁路判断

原因：

- `DV_MEM_USER_REGISTER` 已经由驱动显式返回“已注册”的语义
- 如果继续复用 `DV_MEM_USER_MALLOC` 分支，会把驱动显式语义降级为 Runtime 本地登记表推断
- 这会增加行为不一致风险，不利于兼容和诊断

## 3. 影响范围

直接影响：

- `rtPointerGetAttributes`
- `rtsPointerGetAttributes`
- `aclrtPointerGetAttributes`

间接受影响：

- 依赖 Host/Device 地址分类的拷贝路径
- TDT / dataset 的地址类型判断
- 相关日志与故障定位路径

## 4. 测试建议

### 4.1 核心验证目标

测试需要同时验证两件事：

1. 新驱动返回 `DV_MEM_USER_REGISTER` 时，Runtime 识别是否正确
2. 历史场景是否保持兼容，不出现误判

### 4.2 推荐测试项

#### 用例 1：已注册 host 用户内存属性查询

操作：

- 使用 `malloc` 申请 host 内存
- 调用 `aclrtHostRegister` 或等价 Runtime 注册接口
- 调用 `aclrtPointerGetAttributes`
- 如具备 Runtime 内部测试能力，再调用 `rtPointerGetAttributes`

预期：

- `aclrtPointerGetAttributes.location.type == HOST`
- `rtPointerGetAttributes.memoryType == RT_MEMORY_TYPE_USER`
- `rtPointerGetAttributes.locationType == RT_MEMORY_LOC_HOST`

#### 用例 2：未注册 host 用户内存兼容性验证

操作：

- 使用 `malloc` 申请 host 内存
- 不调用 register
- 查询属性

预期：

- 保持历史版本语义
- 不应被误判为 `HOST`

#### 用例 3：Device/DVPP/SVM 回归验证

操作：

- 分别申请 device memory、DVPP memory、SVM/managed memory
- 查询属性

预期：

- Device 仍为 `DEVICE`
- DVPP 保持历史结果
- SVM 仍为 `MANAGED`

#### 用例 4：Memcpy 路径验证

操作：

- 对已注册的 host 用户内存执行 H2D / D2H 拷贝

预期：

- 按 Host 路径处理
- 无地址类型异常
- 数据一致性正确

#### 用例 5：TDT / dataset 地址分类验证

操作：

- 将已注册 host 用户内存放入 dataset/dataitem

预期：

- 被识别为 Host 数据
- 不误判为 Device
- 不破坏原有混合校验行为

#### 用例 6：HostRegister/HostUnregister 生命周期验证

操作：

- `malloc`
- 查询属性
- `HostRegister`
- 再次查询属性
- `HostUnregister`
- 再次查询属性

预期：

- 注册前为未注册语义
- 注册后为 Host 已注册语义
- 反注册后恢复为历史未注册语义

## 5. 兼容性判断标准

兼容通过的标准如下：

- 新驱动环境下，已注册 host 用户内存能稳定识别为 Host
- 未注册 host 用户内存不被误识别为 Host
- Device/DVPP/SVM 结果与历史版本一致
- memcpy、TDT 等依赖地址分类的业务路径无异常
- 新旧驱动环境对比下，老场景无回归

兼容失败的典型现象如下：

- 已注册 `malloc` host 内存仍被识别为 `UNREGISTERED`
- 未注册 `malloc` host 内存被错误识别为 `HOST`
- Device/DVPP/SVM 分类变化
- TDT 或 memcpy 路径出现地址类型误判

## 6. 建议测试矩阵

| Case ID | 测试标题 | 优先级 | 建议环境 |
| --- | --- | --- | --- |
| MEM-ATTR-001 | 已注册 host 用户内存属性识别 | P0 | 新驱动 |
| MEM-ATTR-002 | 未注册 host 用户内存兼容性验证 | P0 | 新驱动/历史驱动 |
| MEM-ATTR-003 | Device 内存属性无回归 | P1 | 新驱动/历史驱动 |
| MEM-ATTR-004 | DVPP 内存属性无回归 | P1 | 新驱动/历史驱动 |
| MEM-ATTR-005 | SVM/Managed 内存属性无回归 | P1 | 新驱动/历史驱动 |
| MEM-ATTR-006 | 已注册 host 用户内存 H2D/D2H 拷贝验证 | P0 | 新驱动 |
| MEM-ATTR-007 | 已注册 host 用户内存 TDT/dataset 分类验证 | P1 | 新驱动 |
| MEM-ATTR-008 | HostRegister/HostUnregister 生命周期验证 | P0 | 新驱动 |
| MEM-ATTR-009 | 新旧驱动行为对比验证 | P0 | 新驱动/历史驱动 |

## 7. 本次 UT 补充结论

本次已补充 `DV_MEM_USER_REGISTER` 对应 UT，验证：

- `PointerGetAttributes` 返回 `RT_MEMORY_TYPE_USER`
- `PointerGetAttributes` 返回 `RT_MEMORY_LOC_HOST`
- `PtrGetAttributes` 返回 `RT_MEMORY_LOC_HOST`
- Host 场景下 `location.id == 0`

## 8. 本次 UT 复盘

### 8.1 ccache 构建问题

UT 执行过程中，曾出现：

- `CCACHE_PROGRAM-NOTFOUND`
- gtest 三方构建失败

根因是本地环境未安装 `ccache`，属于测试环境问题，不属于本次业务改动引入的问题。

### 8.2 AddressSanitizer:DEADLYSIGNAL

新增 UT 初版中，测试使用了伪造地址 `0x1000`。

该构造会在 ASan 环境下触发非法地址访问风险，导致执行时持续打印：

- `AddressSanitizer:DEADLYSIGNAL`

后续已修正为使用真实对象地址作为测试输入。

结论：

- `DEADLYSIGNAL` 问题属于测试构造不合理
- 不属于 `DV_MEM_USER_REGISTER` 业务适配逻辑缺陷
- 修正后单用例执行正常

## 9. 对测试人员的执行建议

建议测试人员按以下顺序执行：

1. 先跑属性查询专项用例，确认新类型映射正确
2. 再跑 memcpy/TDT 等业务链路回归
3. 最后做新旧驱动兼容性对比验证

日志观测建议：

- 优先看属性查询返回值
- 如具备日志能力，再观察 `drvMemGetAttribute memType`
- 新驱动场景重点关注 `0x0100` 是否映射为 Host 语义

## 10. 归档结论

本次 `DV_MEM_USER_REGISTER` 适配的结论如下：

- 代码适配方向正确
- 语义上应归类为 Host 已注册用户内存
- 对上层接口的影响主要体现在地址属性识别和 Host/Device 路由
- 兼容性重点在于“新类型生效、老场景不回归”
- 已补充对应 UT，并完成对测试构造问题的修正
