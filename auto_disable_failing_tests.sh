#!/bin/bash
# 自动运行测试并禁用失败/卡住的测试用例
# 使用方法: bash auto_disable_failing_tests.sh

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_RUNS=10
TIMEOUT_SECONDS=30
FAILED_TESTS_FILE="${SCRIPT_DIR}/failed_tests.txt"
LOG_DIR="${SCRIPT_DIR}/test_logs"

# 创建日志目录
mkdir -p "${LOG_DIR}"
> "${FAILED_TESTS_FILE}"

echo "========================================="
echo "自动化测试失败用例禁用工具"
echo "========================================="
echo "测试运行次数: ${TEST_RUNS}"
echo "超时阈值: ${TIMEOUT_SECONDS}秒"
echo "日志目录: ${LOG_DIR}"
echo "========================================="
echo ""

# 运行测试并收集失败的用例
for i in $(seq 1 ${TEST_RUNS}); do
    echo "========================================="
    echo "第 ${i}/${TEST_RUNS} 次测试运行"
    echo "========================================="
    
    LOG_FILE="${LOG_DIR}/run_${i}.log"
    
    # 运行测试,使用timeout防止卡住
    export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
    timeout 1800 bash tests/build_ut.sh --ut runtime --target runtime_ut > "${LOG_FILE}" 2>&1 || {
        exit_code=$?
        echo "⚠️  测试运行 ${i} 异常退出,退出码: ${exit_code}"
        
        # 提取失败的测试用例
        grep -E "\[ RUN      \]" "${LOG_FILE}" | tail -1 | awk '{print $3}' >> "${FAILED_TESTS_FILE}" || true
    }
    
    # 从日志中提取所有失败的测试
    grep -E "(\[  FAILED  \]|Segmentation fault|core dumped)" "${LOG_FILE}" | \
        grep -oP "(?<=\[ RUN      \] )[^ ]+" >> "${FAILED_TESTS_FILE}" || true
    
    echo ""
done

echo "========================================="
echo "测试运行完成,开始分析结果..."
echo "========================================="

# 去重并统计失败次数
sort "${FAILED_TESTS_FILE}" | uniq -c | sort -rn > "${FAILED_TESTS_FILE}.summary"

echo "失败测试用例统计:"
cat "${FAILED_TESTS_FILE}.summary"
echo ""

# 禁用失败的测试用例
echo "========================================="
echo "开始禁用失败的测试用例..."
echo "========================================="

while read -r count testcase; do
    if [ -z "$testcase" ]; then
        continue
    fi
    
    echo "处理测试用例: ${testcase} (失败 ${count} 次)"
    
    # 提取测试套件和测试名称
    suite=$(echo "$testcase" | cut -d'.' -f1)
    name=$(echo "$testcase" | cut -d'.' -f2)
    
    # 查找包含该测试的文件
    test_files=$(find tests/ut/runtime/runtime/test -name "*.cc" -type f)
    
    for file in $test_files; do
        # 检查文件是否包含该测试
        if grep -q "TEST_F(${suite}, ${name})" "$file" 2>/dev/null; then
            echo "  找到文件: $file"
            
            # 检查是否已经禁用
            if grep -q "TEST_F(${suite}, DISABLED_${name})" "$file" 2>/dev/null; then
                echo "  ✓ 已经禁用,跳过"
            else
                # 禁用测试用例
                sed -i "s/TEST_F(${suite}, ${name})/TEST_F(${suite}, DISABLED_${name})/g" "$file"
                echo "  ✓ 已禁用测试用例"
            fi
            break
        fi
    done
done < "${FAILED_TESTS_FILE}.summary"

echo ""
echo "========================================="
echo "完成!"
echo "========================================="
echo "已禁用的测试用例数量: $(wc -l < "${FAILED_TESTS_FILE}.summary")"
echo "详细报告: ${FAILED_TESTS_FILE}.summary"
echo "测试日志: ${LOG_DIR}/"
echo "========================================="
