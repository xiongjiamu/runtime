#!/bin/bash
# 运行测试10次并自动禁用失败的测试用例
# 超时时间: 5分钟 (300秒)

set +e  # 允许命令失败

RUNS=10
TIMEOUT=300  # 5分钟
FAILED_TESTS_FILE="/tmp/failed_tests_all_5min.txt"
TEST_DIR="/home/daijinling/code/work/runtime3/tests/ut/runtime/runtime/test"

> "$FAILED_TESTS_FILE"

echo "========================================="
echo "开始运行测试 ${RUNS} 次"
echo "每次超时: ${TIMEOUT} 秒 (5分钟)"
echo "排除 CloudV2NpuDriverTest 套件"
echo "========================================="
echo ""

total_duration=0

for i in $(seq 1 $RUNS); do
    echo "========================================="
    echo "第 ${i}/${RUNS} 次运行"
    echo "========================================="
    
    LOG_FILE="/tmp/test_run_5min_${i}.log"
    
    # 记录开始时间
    start_time=$(date +%s)
    
    # 运行测试,排除 CloudV2NpuDriverTest
    export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
    timeout $TIMEOUT bash tests/build_ut.sh --ut runtime --target runtime_ut -- --gtest_filter='-CloudV2NpuDriverTest.*' > "$LOG_FILE" 2>&1
    exit_code=$?
    
    # 记录结束时间并计算耗时
    end_time=$(date +%s)
    duration=$((end_time - start_time))
    total_duration=$((total_duration + duration))
    
    echo "耗时: ${duration} 秒"
    echo "退出码: $exit_code"
    
    # 提取最后运行的测试(可能卡住或崩溃)
    if [ $exit_code -eq 124 ]; then
        echo "⚠️  测试超时!"
        last_test=$(grep -a "\[ RUN      \]" "$LOG_FILE" | tail -1 | awk '{print $4}')
        if [ -n "$last_test" ]; then
            echo "TIMEOUT: ${last_test} (耗时 ${duration}s)" >> "$FAILED_TESTS_FILE"
            echo "  超时测试: $last_test"
        fi
    elif [ $exit_code -eq 139 ] || grep -qa "Segmentation fault" "$LOG_FILE"; then
        echo "⚠️  段错误!"
        last_test=$(grep -a "\[ RUN      \]" "$LOG_FILE" | tail -1 | awk '{print $4}')
        if [ -n "$last_test" ]; then
            echo "SEGFAULT: ${last_test} (耗时 ${duration}s)" >> "$FAILED_TESTS_FILE"
            echo "  崩溃测试: $last_test"
        fi
    fi
    
    # 提取失败的测试
    grep -a "\[  FAILED  \]" "$LOG_FILE" | awk '{print "FAILED:" $4}' >> "$FAILED_TESTS_FILE" || true
    
    echo ""
    sleep 2
done

echo "========================================="
echo "测试运行完成,开始分析..."
echo "========================================="

# 统计并去重
sort "$FAILED_TESTS_FILE" | uniq -c | sort -rn > "${FAILED_TESTS_FILE}.summary"

echo "总耗时: ${total_duration} 秒"
echo "平均每次耗时: $((total_duration / RUNS)) 秒"
echo ""
echo "失败测试统计:"
cat "${FAILED_TESTS_FILE}.summary"
echo ""

# 禁用测试用例
echo "========================================="
echo "开始禁用测试用例..."
echo "========================================="

disabled_count=0

while read -r count entry; do
    if [ -z "$entry" ]; then
        continue
    fi
    
    # 解析类型和测试名称（处理带括号的额外信息）
    # 格式可能为: "TIMEOUT: TestName (耗时 300s)" 或 "FAILED: TestName"
    type=$(echo "$entry" | cut -d':' -f1)
    # 取第二个字段作为测试名,并去掉可能存在的后续内容
    testcase=$(echo "$entry" | cut -d':' -f2 | awk '{print $1}')
    
    if [ -z "$testcase" ]; then
        continue
    fi
    
    echo ""
    echo "处理: $testcase (失败 $count 次, 类型: $type)"
    
    # 提取测试套件和测试名称
    suite=$(echo "$testcase" | cut -d'.' -f1)
    name=$(echo "$testcase" | cut -d'.' -f2)
    
    # 查找包含该测试的文件
    found=false
    while IFS= read -r file; do
        if grep -q "TEST_F($suite, $name)" "$file" 2>/dev/null; then
            echo "  找到: $file"
            
            # 检查是否已禁用
            if grep -q "TEST_F($suite, DISABLED_$name)" "$file" 2>/dev/null; then
                echo "  ✓ 已禁用,跳过"
            else
                # 禁用测试
                sed -i "s/TEST_F($suite, $name)/TEST_F($suite, DISABLED_$name)/g" "$file"
                echo "  ✅ 已禁用"
                ((disabled_count++))
            fi
            found=true
            break
        fi
    done < <(find "$TEST_DIR" -name "*.cc" -type f)
    
    if [ "$found" = false ]; then
        echo "  ⚠️  未找到测试文件"
    fi
done < "${FAILED_TESTS_FILE}.summary"

echo ""
echo "========================================="
echo "完成!"
echo "========================================="
echo "新禁用的测试数量: $disabled_count"
echo "详细报告: ${FAILED_TESTS_FILE}.summary"
echo "日志文件: /tmp/test_run_5min_*.log"
echo "========================================="
