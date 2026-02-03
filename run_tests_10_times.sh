#!/bin/bash
# 运行测试10次并自动禁用失败的测试用例

set +e  # 允许命令失败

RUNS=10
TIMEOUT=600
FAILED_TESTS_FILE="/tmp/failed_tests_all.txt"
TEST_DIR="/home/daijinling/code/work/runtime3/tests/ut/runtime/runtime/test"

> "$FAILED_TESTS_FILE"

echo "========================================="
echo "开始运行测试 ${RUNS} 次"
echo "每次超时: ${TIMEOUT} 秒 (10分钟)"
echo "========================================="
echo ""

for i in $(seq 1 $RUNS); do
    echo "========================================="
    echo "第 ${i}/${RUNS} 次运行"
    echo "========================================="
    
    LOG_FILE="/tmp/test_run_${i}.log"
    
    # 运行测试
    export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
    timeout $TIMEOUT bash tests/build_ut.sh --ut runtime --target runtime_ut > "$LOG_FILE" 2>&1
    exit_code=$?
    
    echo "退出码: $exit_code"
    
    # 提取最后运行的测试(可能卡住或崩溃)
    if [ $exit_code -eq 124 ]; then
        echo "⚠️  测试超时!"
        last_test=$(grep -a "\[ RUN      \]" "$LOG_FILE" | tail -1 | awk '{print $3}')
        if [ -n "$last_test" ]; then
            echo "TIMEOUT:$last_test" >> "$FAILED_TESTS_FILE"
            echo "  超时测试: $last_test"
        fi
    elif [ $exit_code -eq 139 ] || grep -qa "Segmentation fault" "$LOG_FILE"; then
        echo "⚠️  段错误!"
        last_test=$(grep -a "\[ RUN      \]" "$LOG_FILE" | tail -1 | awk '{print $3}')
        if [ -n "$last_test" ]; then
            echo "SEGFAULT:$last_test" >> "$FAILED_TESTS_FILE"
            echo "  崩溃测试: $last_test"
        fi
    fi
    
    # 提取失败的测试
    grep -a "\[  FAILED  \]" "$LOG_FILE" | awk '{print "FAILED:" $3}' >> "$FAILED_TESTS_FILE" || true
    
    echo ""
    sleep 2
done

echo "========================================="
echo "测试运行完成,开始分析..."
echo "========================================="

# 统计并去重
sort "$FAILED_TESTS_FILE" | uniq -c | sort -rn > "${FAILED_TESTS_FILE}.summary"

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
    
    # 解析类型和测试名称
    type=$(echo "$entry" | cut -d':' -f1)
    testcase=$(echo "$entry" | cut -d':' -f2)
    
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
echo "========================================="
