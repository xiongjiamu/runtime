/init
生成AGENTS.md生成

目标是将adump的覆盖率提升到90%。

feedback过程：
1. 执行'bash tests/build_ut.sh --ut=adump --target=adump_ut -c'没有输出覆盖率，先修复下这个问题。
2. 你可以执行测试下，还是没有覆盖率。
3. 按照以下说明安装和配置 oh-my-opencode：https://raw.githubusercontent.com/code-yeongyu/oh-my-opencode/refs/heads/master/docs/guide/installation.md
4. ulw:将adump的覆盖率提升到90%。

关键thinking的过程：
1. 首先分析当前的覆盖率报告，找出哪些文件/函数的覆盖率低
2. 查看这些低覆盖率的文件代码
3. 为这些代码编写新的单元测试来提高覆盖率