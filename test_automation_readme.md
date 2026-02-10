# 自动化测试脚本使用说明

## 1. 脚本说明

该脚本用于自动化运行单元测试多次（默认10次），以检测不稳定的测试用例（Flaky Tests）。脚本会自动：
- 运行测试并记录日志
- 统计每次运行的耗时
- 捕获超时（Timeout）、崩溃（Segfault）和失败（Failed）的测试
- 自动修改代码禁用发现的问题测试用例
- 生成统计报告

## 2. 使用命令

### 3分钟超时版本 (推荐)
```bash
bash run_tests_10_times_3min.sh 2>&1 | tee /tmp/auto_disable_3min_log.txt
```

### 5分钟超时版本
```bash
bash run_tests_10_times_5min.sh 2>&1 | tee /tmp/auto_disable_5min_v2_log.txt
```

## 3. 输出日志说明

脚本执行后共生成 **13 个** 日志文件。

### 3.1 运行详情日志 (10个)
每次独立运行的完整日志，包含具体的报错信息和堆栈。
- **3分钟版本**: `/tmp/test_run_3min_1.log` ... `/tmp/test_run_3min_10.log`
- **5分钟版本**: `/tmp/test_run_5min_1.log` ... `/tmp/test_run_5min_10.log`

### 3.2 统计报告文件 (2个)
脚本运行结束后生成的汇总信息。
- **原始数据**: 
  - `/tmp/failed_tests_all_3min.txt` (包含所有检测到的失败记录)
- **统计报告**: 
  - `/tmp/failed_tests_all_3min.txt.summary` (去重并排序后的统计结果)

### 3.3 控制台日志 (1个)
这是由 `tee` 命令生成的主机终端标准输出记录，包含脚本的实时进度、每次运行的耗时和精简的错误提示。
- **3分钟版本**: `/tmp/auto_disable_3min_log.txt`
- **5分钟版本**: `/tmp/auto_disable_5min_v2_log.txt`
