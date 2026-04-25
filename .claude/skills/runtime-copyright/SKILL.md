---
name: runtime-copyright
description: 对 Runtime 仓库本次变更的文件执行 Copyright 头部检查与修复。新增文件添加当前年份的 Copyright，已有文件保持原 Copyright 年份不变，重命名文件不修改 Copyright。当用户请求检查或修复 Copyright、运行 /runtime-copyright 时触发。
---

# Runtime Copyright 检查与修复

对当前 git 工作区中变更的文件执行 Copyright 头部检查与修复。

## Copyright 模板

### C/C++ 文件（.h / .cc / .hpp / .cpp）

```cpp
/**
 * Copyright (c) <YEAR> Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
```

### CMake 文件（.cmake / CMakeLists.txt）

```cmake
# -----------------------------------------------------------------------------------------------------------
# Copyright (c) <YEAR> Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
```

### Python 文件（.py）

```python
# -----------------------------------------------------------------------------------------------------------
# Copyright (c) <YEAR> Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
```

注意：Python 文件若以 shebang（`#!/usr/bin/env python`）或编码声明（`# coding=utf-8`）开头，Copyright 头插入在这些行之后。

### Shell 脚本（.sh）

```bash
# -----------------------------------------------------------------------------------------------------------
# Copyright (c) <YEAR> Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
```

注意：Shell 脚本若以 shebang（`#!/bin/bash`）开头，Copyright 头插入在 shebang 行之后。

## 核心规则

1. **新增文件**：必须添加 Copyright 头，`<YEAR>` 使用当前年份
2. **修改的已有文件**：Copyright 年份保持原值，不得修改
3. **重命名文件**：不修改 Copyright（即使文件内容有改动，只要 git 识别为重命名，Copyright 年份保持不变）
4. **已有 Copyright 的文件**：不重复添加，仅检查格式是否正确

## 执行流程

### 1. 获取变更文件分类

```bash
# 获取新增文件（状态为 A）
git diff --cached --name-status --diff-filter=A -- '*.cc' '*.h' '*.hpp' '*.cpp' '*.cmake' '*.py' '*.sh' 'CMakeLists.txt'
git diff --name-status --diff-filter=A -- '*.cc' '*.h' '*.hpp' '*.cpp' '*.cmake' '*.py' '*.sh' 'CMakeLists.txt'

# 获取未追踪的新文件
git ls-files --others --exclude-standard -- '*.cc' '*.h' '*.hpp' '*.cpp' '*.cmake' '*.py' '*.sh' 'CMakeLists.txt'

# 获取修改文件（状态为 M）
git diff --cached --name-status --diff-filter=M -- '*.cc' '*.h' '*.hpp' '*.cpp' '*.cmake' '*.py' '*.sh' 'CMakeLists.txt'
git diff --name-status --diff-filter=M -- '*.cc' '*.h' '*.hpp' '*.cpp' '*.cmake' '*.py' '*.sh' 'CMakeLists.txt'

# 获取重命名文件（状态为 Rxx）
git diff --cached --name-status | grep '^R'
git diff --name-status | grep '^R'
```

### 2. 处理新增文件

对每个新增文件：

1. 检查文件是否已包含 Copyright 头（搜索 `Copyright (c)` 字样）
2. 若无 Copyright 头，根据文件扩展名选择对应模板，将 `<YEAR>` 替换为当前年份，插入到文件头部
3. 注意保留文件原有的 shebang 行和编码声明行

### 3. 处理修改的已有文件

对每个修改的已有文件：

1. 检查文件是否包含 Copyright 头
2. 若已包含，验证格式是否完整正确（许可证文本是否完整），**不得修改年份**
3. 若缺失 Copyright 头（极少数历史遗留情况），提醒用户但不自动添加（因为无法确定原始年份）

### 4. 处理重命名文件

重命名文件不做任何 Copyright 修改，直接跳过。

### 5. 输出报告

按以下格式输出处理结果：

```
## Copyright 检查报告

### 新增 Copyright（<N> 个文件）
- <文件路径>：已添加 <YEAR> 年 Copyright

### 已有 Copyright 无需修改（<N> 个文件）
- <文件路径>：Copyright <原年份>，保持不变

### 重命名文件已跳过（<N> 个文件）
- <文件路径>：重命名自 <原路径>，跳过

### 需关注（<N> 个文件）
- <文件路径>：缺少 Copyright 头，但为已有文件，建议人工确认年份后添加
```