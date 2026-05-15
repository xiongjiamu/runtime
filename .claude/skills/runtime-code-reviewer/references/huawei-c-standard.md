# 华为C语言编程规范精要

> **来源**: DKBA 2826-2011.5 华为技术有限公司C语言编程规范
> **用途**: 作为 runtime-code-reviewer skill 的规则引用文档
> **更新日期**: 2026-04-27

---

## 目录

- [第1章 头文件](#第1章-头文件)
- [第2章 函数](#第2章-函数)
- [第3章 标识符命名](#第3章-标识符命名)
- [第4章 变量](#第4章-变量)
- [第5章 宏、常量](#第5章-宏常量)
- [第6章 质量保证](#第6章-质量保证)
- [第7章 程序效率](#第7章-程序效率)
- [第8章 注释](#第8章-注释)
- [第9章 排版与格式](#第9章-排版与格式)
- [第10章 表达式](#第10章-表达式)
- [第11章 编辑编译](#第11章-编辑编译)
- [第12章 可测性](#第12章-可测性)
- [第13章 安全性](#第13章-安全性)
- [第14章 单元测试](#第14章-单元测试)
- [第15章 可移植性](#第15章-可移植性)

---

## 第1章 头文件

### 原则

#### 原则1.1 合理划分头文件

头文件应按功能模块划分，避免"万能头文件"。

#### 原则1.2 头文件职责单一

头文件应只包含接口声明，不应包含实现代码。

### 规则

#### 规则1.1 每一个.c文件应有一个同名.h文件

.c源文件必须有对应的.h头文件，用于声明对外接口。

```c
// 正确：源文件和头文件对应
// device_manager.c
#include "device_manager.h"

// device_manager.h
#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H
// 接口声明
#endif
```

#### 规则1.2 禁止头文件循环依赖

头文件A依赖B，B依赖C，C依赖A，形成循环依赖将导致编译错误。

```c
// 错误：循环依赖
// a.h includes b.h
// b.h includes c.h
// c.h includes a.h

// 正确：通过前向声明或重构避免循环
// a.h: struct B; // 前向声明
```

#### 规则1.3 禁止包含用不到的头文件

不使用的头文件不应包含，会增加编译依赖和编译时间。

#### 规则1.4 头文件应自包含

头文件应包含其依赖的所有头文件，使用者只需包含该头文件即可。

#### 规则1.5 头文件应有包含保护

使用 `#ifndef`/`#define`/`#endif` 或 `#pragma once` 防止重复包含。

```c
// 方式1：传统方式
#ifndef MODULE_NAME_H
#define MODULE_NAME_H
// 头文件内容
#endif

// 方式2：编译器支持时
#pragma once
```

#### 规则1.6 禁止在头文件中定义变量

头文件只声明，不定义。变量定义应在源文件中。

```c
// 错误：头文件定义变量
int g_counter = 0;  // 避免多文件包含导致重复定义

// 正确：头文件声明，源文件定义
// header.h
extern int g_counter;

// source.c
int g_counter = 0;
```

#### 规则1.7 只通过头文件使用外部接口

使用外部模块功能时，只能通过其公开的头文件，不应直接引用内部实现。

#### 规则1.8 禁止在 extern "C" 中包含头文件

C++中 extern "C" 块内不应包含头文件，会导致链接问题。

```cpp
// 错误
extern "C" {
#include "some_header.h"  // 错误位置
}

// 正确
extern "C" {
// 只放C函数声明
void c_function();
}
```

---

## 第2章 函数

### 原则

#### 原则2.1 一个函数仅完成一件功能

函数应职责单一，避免"上帝函数"。

#### 原则2.2 重复代码提炼成函数

相同或相似代码应提取为公共函数。

### 规则

#### 规则2.1 函数长度不超过50行（非空非注释）

过长函数难以理解和维护，应拆分。

```c
// 错误：函数过长
void ProcessData() {
    // 200行代码...
}

// 正确：拆分为多个小函数
void ProcessData() {
    ValidateInput();
    TransformData();
    OutputResult();
}
```

#### 规则2.2 函数嵌套深度不超过4层

过深嵌套降低可读性，应使用提前返回或提取函数。

```c
// 错误：嵌套过深
void func() {
    if (cond1) {
        if (cond2) {
            if (cond3) {
                if (cond4) {
                    if (cond5) {  // 第5层嵌套
                        // ...
                    }
                }
            }
        }
    }
}

// 正确：提前返回
void func() {
    if (!cond1) return;
    if (!cond2) return;
    if (!cond3) return;
    if (!cond4) return;
    // 处理逻辑
}
```

#### 规则2.3 可重入函数应避免使用共享变量

可重入函数不应依赖全局或静态变量，确保多线程安全。

```c
// 错误：依赖全局变量
int g_state;
int GetValue() { return g_state; }

// 正确：通过参数传递
int GetValue(int *state) { return *state; }
```

#### 规则2.4 对参数合法性进行检查

函数入口应检查参数合法性，特别是指针参数。

```c
// 正确：参数检查
int Process(const char *input) {
    if (input == NULL) {
        return ERROR_INVALID_PARAM;
    }
    // 处理逻辑
}
```

#### 规则2.5 对函数返回值进行全面处理

调用函数后应检查并处理返回值，不应忽略。

```c
// 错误：忽略返回值
WriteData(buffer);

// 正确：检查返回值
int ret = WriteData(buffer);
if (ret != SUCCESS) {
    HandleError(ret);
}
```

#### 规则2.6 函数扇入扇出合理

- 扇入（被调用数）：合理，说明复用度高
- 扇出（调用数）：不超过7，说明职责过重

#### 规则2.7 废弃代码及时清除

不再使用的代码应及时删除，不应注释保留。

### 建议

#### 建议2.4 函数参数不超过5个

过多参数降低可读性，可考虑使用结构体封装。

```c
// 错误：参数过多
void Init(int a, int b, int c, int d, int e, int f, int g);

// 正确：结构体封装
struct Config {
    int a, b, c, d, e, f, g;
};
void Init(const Config *cfg);
```

---

## 第3章 标识符命名

### 原则

#### 原则3.1 标识符命名清晰

命名应表达意图，避免无意义缩写。

### 规则

#### 规则3.1 全局变量命名

全局变量使用 `g_` 前缀，便于识别和追踪。

```c
// 正确
int g_deviceCount;
char *g_errorMessage;
```

#### 规则3.2 静态变量命名

静态变量使用 `s_` 前缀。

```c
// 正确
static int s_instanceCount;
```

#### 规则3.3 布尔变量命名

布尔变量使用 `is`/`has`/`can` 等前缀，表达判断语义。

```c
// 正确
bool isValid;
bool hasPermission;
bool canRead;
```

### 建议

#### 建议3.1 函数命名表达意图

函数名应清晰表达功能，动词+名词结构。

```c
// 正确
int GetDeviceCount();
void SetTimeout(int ms);
bool ValidateInput(const char *input);
```

#### 建议3.2 避免无意义缩写

缩写应有共识，避免自创。

```c
// 错误：无意义缩写
int cnt;  // count
char *msg;  // message

// 正确：完整或共识缩写
int count;
char *message;  // 或 msg（共识缩写）
```

---

## 第4章 变量

### 原则

#### 原则4.1 一个变量只有一个功能

变量不应被赋予多个含义。

#### 原则4.2 结构体职责单一

结构体应紧密相关，避免"万能结构体"。

#### 原则4.3 少用全局变量

全局变量增加耦合，应尽量减少使用。

### 规则

#### 规则4.1 防止局部变量与全局变量同名

同名变量会隐藏全局变量，导致误用。

```c
// 错误：同名冲突
int g_count;
void func() {
    int count = 0;  // 隐藏全局变量
    count++;  // 操作局部而非全局
}

// 正确：使用不同名称或明确引用
void func() {
    int localCount = 0;
    g_count++;  // 明确操作全局
}
```

#### 规则4.2 通讯结构注意字节序

跨平台通讯结构体应考虑字节序问题。

#### 规则4.3 严禁使用未初始化变量

变量声明后必须初始化，未初始化值不确定。

```c
// 错误：未初始化
int count;
int result = count + 1;  // 未初始化使用

// 正确：初始化
int count = 0;
int result = count + 1;
```

### 建议

#### 建议4.3 变量首次使用前初始化

在首次使用位置初始化，而非声明时。

```c
// 推荐：就近初始化
void func() {
    int count;
    // ...其他逻辑
    count = 0;  // 使用前初始化
    Process(count);
}
```

---

## 第5章 宏、常量

### 规则

#### 规则5.1 宏定义表达式使用完备括号

宏参数必须用括号包裹，避免展开错误。

```c
// 错误：缺少括号
#define SQUARE(x) x * x
int a = SQUARE(1 + 2);  // 展开: 1 + 2 * 1 + 2 = 5，而非9

// 正确：完备括号
#define SQUARE(x) ((x) * (x))
int a = SQUARE(1 + 2);  // 展开: ((1 + 2) * (1 + 2)) = 9
```

#### 规则5.2 多条表达式宏使用 do-while(0)

多条语句的宏应使用 `do { ... } while(0)` 包裹，确保语法正确。

```c
// 错误：多条语句无保护
#define SWAP(a, b) \
    temp = a; \
    a = b; \
    b = temp;

// 正确：do-while(0)
#define SWAP(a, b) do { \
    temp = a; \
    a = b; \
    b = temp; \
} while(0)
```

#### 规则5.3 宏参数不允许变化

宏参数在宏体内不应有副作用，避免多次求值问题。

```c
// 错误：参数有副作用
#define MAX(a, b) ((a) > (b) ? (a) : (b))
int x = MAX(i++, j);  // i可能被多次自增

// 正确：使用函数替代
int Max(int a, int b) { return a > b ? a : b; }
```

#### 规则5.4 禁止使用魔鬼数字

无意义的数字应定义为有名称的常量。

```c
// 错误：魔鬼数字
if (status == 3) { }
buffer[255] = 0;

// 正确：有意义的常量
#define STATUS_SUCCESS 3
#define MAX_BUFFER_SIZE 256
if (status == STATUS_SUCCESS) { }
buffer[MAX_BUFFER_SIZE - 1] = 0;
```

### 建议

#### 建议5.1 使用函数代替宏

宏无类型检查，应尽量使用函数替代。

#### 建议5.2 使用 const 代替宏定义常量

常量定义使用 `const` 有类型检查，优于宏。

```c
// 推荐
const int MAX_SIZE = 256;
const char *ERROR_MSG = "Error";

// 避免
#define MAX_SIZE 256
#define ERROR_MSG "Error"
```

---

## 第6章 质量保证

### 原则

#### 原则6.1 代码质量保证优先原则

质量保证应贯穿开发全程，而非事后补救。

### 规则

#### 规则6.1 禁止内存越界

数组访问必须有边界检查，避免越界读写。

```c
// 错误：可能越界
void Process(int index) {
    buffer[index] = value;
}

// 正确：边界检查
void Process(int index) {
    if ((index >= 0) && (index < BUFFER_SIZE)) {
        buffer[index] = value;
    }
}
```

#### 规则6.2 禁止内存泄漏

分配内存必须有对应的释放，异常路径也要释放。

```c
// 错误：异常路径泄漏
void Process() {
    char *buf = malloc(100);
    if (error) {
        return;  // 未释放buf
    }
    free(buf);
}

// 正确：异常路径释放
void Process() {
    char *buf = malloc(100);
    if (error) {
        free(buf);
        return;
    }
    free(buf);
}
```

#### 规则6.3 禁止野指针

指针释放后应置空，避免野指针访问。

```c
// 错误：释放后不置空
free(ptr);
ptr->field = value;  // 野指针访问

// 正确：释放后置空
free(ptr);
ptr = NULL;
```

#### 规则6.4 禁止差1错误

循环边界、数组索引需特别注意差1错误（多1或少1）。

```c
// 错误：差1错误
for (i = 0; i <= SIZE; i++) { }  // 多访问一次

// 正确
for (i = 0; i < SIZE; i++) { }
```

---

## 第7章 程序效率

### 原则

#### 原则7.1 在保证正确性的前提下优化效率

优化不应牺牲正确性和可维护性。

### 建议

#### 建议7.1 循环不变量外提

循环内的不变计算应移到循环外。

```c
// 低效
for (i = 0; i < n; i++) {
    result += value * factor;  // factor不变
}

// 高效
int temp = value * factor;
for (i = 0; i < n; i++) {
    result += temp;
}
```

#### 建议7.2 数组访问顺序优化

多维数组访问应按内存布局顺序，提高缓存效率。

```c
// 低效：跳行访问
for (i = 0; i < ROW; i++) {
    for (j = 0; j < COL; j++) {
        arr[j][i];  // 列优先，跳行
    }
}

// 高效：按行访问
for (i = 0; i < ROW; i++) {
    for (j = 0; j < COL; j++) {
        arr[i][j];  // 行优先，连续
    }
}
```

---

## 第8章 注释

### 原则

#### 原则8.1 优秀的代码可以自我解释

良好的命名和结构比注释更重要。

#### 原则8.2 注释内容清楚、无歧义

注释应准确表达意图，避免二义性。

#### 原则8.3 注释解释代码意图而非重复描述

注释说明"为什么"而非"是什么"。

```c
// 错误：重复描述
i++;  // i加1

// 正确：解释意图
i++;  // 移到下一个元素
```

### 规则

#### 规则8.1 维护代码周边注释一致性

修改代码时同步更新相关注释。

#### 规则8.2 文件头部注释完整

文件开头应有版权、功能、作者等信息。

```c
/**
 * @file device_manager.c
 * @brief 设备管理模块
 * @author xxx
 * @date 2026-04-24
 */
```

#### 规则8.3 函数声明/定义处注释规范

函数注释说明功能、参数、返回值。

```c
/**
 * @brief 获取设备数量
 * @param[out] count 设备数量指针
 * @return 成功返回0，失败返回错误码
 */
int GetDeviceCount(int *count);
```

#### 规则8.4 全局变量要有详细注释

全局变量影响范围广，必须有详细说明。

```c
// 全局设备计数器，记录当前连接设备数
int g_deviceCount = 0;
```

#### 规则8.5 注释位置规范

注释应与代码就近放置。

#### 规则8.6 switch case 穿透需注释

switch语句的fall-through必须有注释说明。

```c
switch (type) {
    case TYPE_A:
        // fall-through: TYPE_A处理后继续TYPE_B逻辑
    case TYPE_B:
        Process();
        break;
}
```

---

## 第9章 排版与格式

### 规则

#### 规则9.1 使用4空格缩进

禁止使用Tab缩进，保持跨编辑器一致性。

#### 规则9.2 一行一语句

每行只写一条语句。

```c
// 错误：多语句一行
a = 1; b = 2;

// 正确：一行一语句
a = 1;
b = 2;
```

#### 规则9.3 大括号风格统一

- 函数定义：Allman风格（大括号换行）
- 控制语句：K&R风格（大括号同行）

```c
// 函数：Allman风格
void Function()
{
    // ...
}

// 控制语句：K&R风格
if (condition) {
    // ...
} else {
    // ...
}
```

#### 规则9.4 单行语句不省略大括号

即使单条语句，控制块也应有大括号。

```c
// 错误：省略大括号
if (condition)
    statement;

// 正确：保留大括号
if (condition) {
    statement;
}
```

#### 规则9.5 长行合理换行

超过列宽限制的行应在合理位置换行。

```c
// 正确：合理换行
int result = ComputeValue(
    param1,
    param2,
    param3
);
```

---

## 第10章 表达式

### 规则

#### 规则10.1 表达式值应与运算次序无关

表达式不应依赖运算次序的副作用。

```c
// 错误：依赖次序
i++ + i++;  // 未定义行为

// 正确
i++;
i++;
```

### 建议

#### 建议10.1 避免函数调用作为参数

函数调用作为参数可能导致多次求值问题。

```c
// 避免
int result = Compute(GetNext(), GetNext());  // GetNext顺序不确定

// 推荐
int a = GetNext();
int b = GetNext();
int result = Compute(a, b);
```

#### 建议10.2 避免赋值语句在条件/参数中使用

条件表达式或参数中不应包含赋值。

```c
// 避免
if ((ret = Func()) == SUCCESS) { }

// 推荐
ret = Func();
if (ret == SUCCESS) { }
```

#### 建议10.3 使用括号明确操作顺序

复杂表达式应使用括号明确优先级。

```c
// 推荐：括号明确
if ((a > b) && (c < d)) { }
result = (a + b) * (c - d);
```

---

## 第11章 编辑编译

### 规则

#### 规则11.1 使用最高告警级别编译

编译时应开启所有警告，警告即错误。

#### 规则11.2 统一编译开关

项目编译选项应统一配置。

---

## 第12章 可测性

### 原则

#### 原则12.1 模块接口清晰

模块应有清晰的输入输出接口，便于测试。

### 规则

#### 规则12.1 统一调测开关

调试代码应有统一开关，不应散落各处。

---

## 第13章 安全性

### 原则

#### 原则13.1 对用户输入进行检查

所有外部输入必须验证，防止恶意数据。

### 规则

#### 规则13.1 确保所有字符串以NULL结束

字符串必须有终止符，防止越界访问。

```c
// 正确：确保NULL终止
char buf[SIZE];
strncpy(buf, src, SIZE - 1);
buf[SIZE - 1] = '\0';
```

#### 规则13.2 不要将边界不明确字符串写到固定数组

目标数组必须有足够空间。

```c
// 错误：目标可能不足
char buf[10];
strcpy(buf, input);  // input可能超过10

// 正确：检查长度
if (strlen(input) < sizeof(buf)) {
    strcpy(buf, input);
}
```

#### 规则13.3 避免整数溢出

大数运算应检查溢出。

```c
// 正确：溢出检查
if ((a > 0) && (b > INT_MAX - a)) {
    // 溢出处理
}
```

#### 规则13.4 避免符号错误

注意有符号/无符号转换。

```c
// 错误：有符号/无符号比较
int i = -1;
size_t s = 10;
if (i < s) { }  // i转为无符号，结果错误

// 正确：显式处理
if ((size_t)i < s) { }
```

#### 规则13.5 避免截断错误

注意数据类型转换截断。

#### 规则13.6 确保格式字符和参数匹配

printf格式字符串与参数类型必须匹配。

```c
// 错误：类型不匹配
printf("%d", 3.14);  // double用%d

// 正确：类型匹配
printf("%f", 3.14);
```

#### 规则13.7 避免用户输入作为格式化字符串

用户输入不应作为printf格式字符串，防止格式化攻击。

```c
// 错误：用户输入作为格式
printf(user_input);

// 正确：固定格式
printf("%s", user_input);
```

#### 规则13.9 使用int类型接受字符I/O返回值

字符IO函数返回int以容纳EOF。

```c
// 错误：char无法区分EOF和有效字符
char c = getchar();

// 正确：int可容纳EOF
int c = getchar();
if (c != EOF) {
    char ch = (char)c;
}
```

#### 规则13.10 防止命令注入

外部命令执行应验证输入。

```c
// 错误：直接执行用户输入
system(user_cmd);

// 正确：验证后执行
if (IsValidCommand(user_cmd)) {
    system(user_cmd);
}
```

---

## 第14章 单元测试

### 原则

#### 原则14.1 编写单元测试用例

每个模块应有对应的单元测试。

---

## 第15章 可移植性

### 规则

#### 规则15.1 禁止使用标准库保留标识符

标准库保留的标识符不应自定义使用。

#### 规则15.2 避免嵌入式汇编

内联汇编降低可移植性，应尽量避免。

---

## 附录：CANN Runtime 项目扩展规则

以下规则基于 CANN Runtime 项目特性和近1000个PR检视意见提取。

### 1. 内存安全扩展

#### 扩展规则：多参数校验顺序

所有入参指针均需校验，顺序：公共参数 → 设备参数 → 实例参数。

```cpp
// 正确顺序
RUNTIME_NULL_NO_PROC_WITH_RET(info);  // 公共参数优先
RUNTIME_NULL_NO_PROC_WITH_RET(dev);   // 设备参数（易遗漏）
RUNTIME_NULL_NO_PROC_WITH_RET(ctx);   // 实例参数
```

#### 扩展规则：避免重复校验

若参数有效性已在上层检查，下层不应重复校验。

### 2. 错误处理扩展

#### 扩展规则：驱动调用返回值必须接收

驱动同步拷贝等调用必须接收并处理返回值。

```cpp
// 错误：忽略返回值
HalMemCopySync(...);

// 正确
aclError ret = HalMemCopySync(...);
ACL_REQUIRES_OK(ret);
```

#### 扩展规则：错误码语义匹配

选择最能表达错误语义的错误码，入参错误用对应错误码而非兜底码。

### 3. 日志规范扩展

#### 扩展规则：禁止打印地址信息

日志中不允许打印指针地址或内存地址。

#### 扩展规则：日志格式统一

- 末尾需加 "." 结束
- 格式统一为 `"key1=%value1, key2=%value2."`

```cpp
// 正确格式
ACL_LOG_INFO("device_id=%u, stream_id=%u, task_id=%u.");
```

#### 扩展规则：格式说明符匹配

| 类型 | 格式说明符 | 示例 |
|------|-----------|------|
| uint32_t | `%u` | `device_id=%u` |
| uint16_t | `%hu` | `core_id=%hu` |
| uint8_t | `%hhu` | `core_type=%hhu` |
| uint64_t | `%llu` | `time=%llu` |
| int32_t | `%d` | `count=%d` |
| error_code | `%#x` | `error_code=%#x` |

### 4. 平台命名规范

#### 扩展规则：禁止David命名

新增代码禁止包含 `David`，应替换为 `StarsV2`。

```cpp
// 错误
struct DavidCoreTimeoutDfxInfo { };
#define DAVID_MAX_CORE_NUM 108

// 正确
struct StarsV2CoreTimeoutDfxInfo { };
#define STARS_V2_MAX_CORE_NUM 108
```

### 5. 代码逻辑扩展

#### 扩展规则：函数职责单一

查询接口不应包含set/cache回填操作。

```cpp
// 错误：查询函数包含set操作
rtError_t GetDeviceNpuArch(uint32_t deviceId, NpuArch* val) {
    rtError_t ret = QueryNpuArchBySocVersion(deviceId, val);
    if (ret == RT_ERROR_NONE) {
        dev->SetNpuArch(*val);  // 查询接口不应有set操作
    }
    return ret;
}

// 正确：查询函数仅查询
rtError_t GetDeviceNpuArch(uint32_t deviceId, NpuArch* val) {
    return QueryNpuArchBySocVersion(deviceId, val);
}
```

### 6. uint类型常量规范

#### 扩展规则：uint类型常量使用U/ULL后缀

无符号整数类型的数值常量在**所有使用场景**中必须使用对应的后缀：`uint32_t`/`uint16_t`/`uint8_t` 使用 `U`，`uint64_t` 使用 `ULL`。

**适用场景**：
1. 变量初始化
2. 判断条件中的比较值
3. 三元表达式、赋值表达式中的值

```cpp
// 错误示例
uint32_t tryCount = 0;                      // 缺少 U 后缀
uint64_t intervalTime = 0U;                 // 后缀错误：uint64_t 应使用 ULL
uint32_t count = 0ULL;                      // 后缀错误：uint32_t 应使用 U

if (coreInfo.subError != 0) { }             // 判断缺少 U 后缀
if (coreInfo.subError != 0ULL) { }          // 后缀错误：uint16_t 应使用 U
((coreInfo.coreType == 0) ? "AIC" : "AIV")  // 表达式缺少 U 后缀

// 正确示例
uint32_t tryCount = 0U;
uint64_t intervalTime = 0ULL;
uint16_t coreId = 0U;
uint8_t coreType = 0U;

if (coreInfo.subError != 0U) { }            // uint16_t subError 用 U
if (timestamp >= 0ULL) { }                  // uint64_t timestamp 用 ULL
((coreInfo.coreType == 0U) ? "AIC" : "AIV") // uint16_t coreType 用 U
for (uint32_t i = 0U; i < maxCount; i++) { }
```

**后缀匹配规则**：
| 类型 | 正确后缀 | 错误示例 |
|------|---------|---------|
| uint64_t | `ULL` | `= 0U` ❌ |
| uint32_t | `U` | `= 0ULL` ❌ |
| uint16_t | `U` | `= 0ULL` ❌ |
| uint8_t | `U` | `= 0ULL` ❌ |
```

**原因**：
1. 明确表达无符号类型语义，避免隐式类型转换
2. 与有符号类型区分，防止整数溢出时的未定义行为
3. 符合项目代码风格一致性要求
4. 判断条件中遗漏后缀是高频问题，需重点检查

---

**文档说明**：本精要文档提取华为C语言编程规范核心规则和建议，用于 runtime-code-reviewer skill 快速引用。完整规范请参阅原PDF文档。