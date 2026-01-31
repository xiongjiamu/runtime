[TOC]

# Runtime源码及发布件简介

## 概述

`Runtime`作为AI计算调度运行平台，提供了`Device`管理、`Context`管理、`Stream`管理、`Event`管理， 内存管理、模型加载与执行、算子加载与执行等`API`，使能硬件资源。

## 发布二进制说明
本目录代码定位为运行时库源码，当前发布多个so。功能及包含源码如下：

### libruntime.so

#### 功能

提供c api的定义

#### 源码路径

- feature/src/api目录：
  - 对外API代码，被GE/HCCL/ACL等链接，会链接slog等三方通用库，以及libruntime_common.so；

  - 通过dlopen libruntime_xx.so，然后dlsym方式获取Runtime::Instance返回的抽象类指针，通过访问该指针的纯虚public方法实现具体功能；

- feature/src/api/api.cc代码：Api::Instance实例构造代码；

- feature/src/plugin_manage/runtime_keeper.cc：
  - RuntimeKeeper 类定义，用于生成全局对象static RuntimeKeeper g_runtimeKeeper，同时负责Runtime::Instance构造；

  - 在RuntimeKeeper类成员中新增so句柄，修改BootRuntime实现，根据芯片形态，构造不同的Runtime::Instance对象指针;

- feature/src/profiler/prof_map_ge_model_device.cc:
  - API代码中使用到的geModelId-deviceId管理单例ProfMapGeModelDevice;

#### 注意事项
- 在低版本CentOS中，会出现glibc(2.x < 2.21)的bug，pthread接口初始化tls失败，因此该so后续不应新增线程变量。

### libruntime_common.so

#### 功能

包含与业务无关的单例/工具等代码，主要用于提供通用功能，保障单例的生命周期与runtime.so生命周期一致性。它们会被API（libruntime.so）和内部代码（libruntime_xx.so）链接。

#### 源码路径

- feature/src/common:工具类代码，单例;

#### 注意事项

为了确保单例生命周期的正确性，libruntime_common.so对应的目录代码会包含单例源码，要求:

- 单例代码中无业务逻辑，无业务相关C++类和对象的使用，即不能直接访问Device/Stream等类对象，指针类型可以使用，但不能通过指针访问其方法或者成员变量;
- 由于该so只能被链接，所以不能反向使用Runtime::Instance，因为该指针在不同的so中实现方法不一致（但是内存中只有一份）;

**举例**: ContextDataManager单例的功能是用map来管理Context指针，提供增删查功能。由于libcommon.so属于依赖关系的最下层，不能向上依赖业务逻辑libruntime_xx.so中的具体Context实现逻辑，因此ContextDataManager单例中只能对Context *进行操作，而不能通过Context 指针访问其具体成员和方法，否则编译libruntime_common.so时会链接失败，找不到Context的具体成员和方法定义。

```C++
class ContextDataManager {
public:
......
private:
  mmRWLock_t setLock_;
  std::unordered_set<Context *> set_;
  mmRWLock_t map_lock_;
  std::unordered_map<Context *, std::shared_ptr<MultiDieContext>> map_;
};
```

### libruntime_xx.so

#### 功能

部署具体业务逻辑代码，除libruntime.so和libruntime_common.so之外的代码。

#### 源码路径

- 除api和common外的业务代码：
  - 不同so的实现差异代码，建议通过子目录隔离，在CMakeLists.txt中target源码目录区分, 会链接slog等三方通用库，链接libruntime_common.so;
- feature/src/plugin_manage/plugin_old_arch.cc：新增构造和析构Runtime对象指针的函数：
  - Runtime* ConstructRuntimeImpl()：根据芯片类型，构造对应的Runtime实例
  - void DestructorRuntimeImpl(Runtime* rt)：删除Runtime实例

#### 注意事项

- libruntime_xx.so以dlopen的方式被libruntime.so打开，被libruntime.so依赖，因此该so中不能调用上层libruntime.so中实现的API接口，即rtXXXX接口，否则会造成反向依赖；
- 不同的libruntime_xx.so中含有不同的Runtime子类实现，Runtime通过public方式继承纯虚接口类RuntimeIntf，实现其纯虚接口，根据C++规范，子类Runtime类的析构过程中，所有的代码，不能调用RuntimeIntf里面的纯虚函数(会导致未定义行为（Undefined Behavior），甚至可能引发程序崩溃（例如触发 pure virtual method called 异常）)
- 低版本的glibc,aarch64等环境有系统bug,该so中不能出现过大的线程变量，__THREAD__LOCAL__ 或thread_local修饰的变量
  如果有较大需求，请优先使用动态pthread_key_t相关方法，代码存放在libruntime_common.so中。
