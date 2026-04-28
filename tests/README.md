# 单元测试 (UT)

编译完成后，用户可以进行单元测试验证项目功能是否正常。

> 说明：执行 UT 用例依赖 googletest 单元测试框架，详细介绍参见 [googletest 官网](https://google.github.io/googletest/advanced.html#running-a-subset-of-the-tests)。

## 快速开始

```bash
# 编译执行acl UT测试用例：
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path={your_3rd_party_path}

# 编译执行所有 UT 测试用例：
bash tests/build_ut.sh --ut=full -c --cann_3rd_lib_path={your_3rd_party_path}
```

**指定测试模块**

通过`--ut`指定模块名称，上述示例中指定的模块名称为`acl`。

`runtime`仓中的`UT`用例按模块分类归档在`tests/ut/`的不同目录下，所有模块名称以及和用例路径的映射关系可以查询`tests/build.sh`中的`ut_path_map`，例如：`acl`模块的`UT`在`tests/ut/acl`下，`runtime`模块的`UT`在`tests/ut/runtime/runtime`下。

**指定测试目标文件**

通过`--target`指定待测用例编译出的具体目标文件，不指定则编译所有测试目标文件。

各个模块所包含的目标文件可以从对应模块的`CMakeLists.txt`文件中查看，或者查询`tests/build.sh`中的`ut_path_map`注释。
例如对于`acl`，从`tests/ut/acl/CMakeLists.txt`中的`add_custom_target`可以看出将编译目标命名为`ascendcl_utest`，并且包含了`ascendcl_c_utest`和`ascendcl_cpp_utest`两个目标文件。上述示例中通过指定`target`为`ascendcl_utest`表示编译执行`acl`模块中的所有用例。也可以指定具体的目标文件进行编译执行(可以同时指定多个，用空格分隔)。

**其他编译参数**

通过`-c`可以获取覆盖率，如无需获取覆盖率，可省略此参数。
> 需先安装 `lcov`(Ubuntu / Debian：`sudo apt install lcov`；openEuler：`sudo dnf install lcov`)；若因版本差异报错，请按提示调整脚本参数。

通过`--asan`可以启用AddressSanitizer进行内存错误检测，如无需启用，可省略此参数。
> AddressSanitizer通常不需要单独安装，已集成在gcc中。如需单独安装asan，请确保与gcc版本兼容，例如gcc 9.5.0匹配libasan6版本。

通过`--cann_3rd_lib_path`指定第三方依赖的路径，建议使用全局路径以避免cmake缓存导致找不到三方库的情况。若在联网环境中，可省略此参数。

更加详细的编译命令参数可以通过`bash tests/build_ut.sh -h`查看。

UT测试用例编译的过程件以及产物位于`output`和`build`下，如果想清除历史编译记录，可以执行如下操作：

```bash
rm -rf output/ build/
```

## 常见问题

### 问题1：编译速度慢
**现象**：只指定`--ut`参数，编译时间很长。

**原因**：如果没有`--target`参数，脚本会编译所有目标。

**解决**：同时指定`--ut`和`--target`参数。

### 问题2：指定 --cann_3rd_lib_path 后仍然尝试下载依赖

**原因**：cmake 缓存

**解决**：
指定绝对路径，或者清理 cmake 缓存。

### 问题3：覆盖率工具版本问题
**现象**：lcov工具报错。

**解决**：根据错误提示调整脚本参数，或安装合适版本的lcov工具。
- Ubuntu/Debian: `sudo apt install lcov`
- openEuler: `sudo dnf install lcov`
