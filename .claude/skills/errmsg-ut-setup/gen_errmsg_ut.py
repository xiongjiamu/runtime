#!/usr/bin/env python3
"""生成 ErrMsg UT - 注释保留完整原始调用，实际调用保留格式但变量替换为常量"""
import json
import os
import re

REPO = '/mnt/workspace/gitCode/cann-fork/runtime'
OUTPUT = '/mnt/workspace/gitCode/cann-fork/runtime/tests/ut/runtime/runtime/test/rt_errmsg_semantic_test.cc'

def simplify_expr(expr):
    """简化表达式：保留格式，替换变量为常量，但不修改字符串内的内容"""
    # 分离字符串和非字符串部分
    parts = []
    i = 0
    in_string = False
    string_char = None
    current = ''
    
    for ch in expr:
        if not in_string:
            if ch in ('"', "'"):
                in_string = True
                string_char = ch
                if current:
                    parts.append(('code', current))
                    current = ''
                current = ch
            else:
                current += ch
        else:
            current += ch
            if ch == string_char and len(current) > 1 and current[-2] != '\\':
                in_string = False
                parts.append(('str', current))
                current = ''
    
    if current:
        parts.append(('code', current) if not in_string else ('str', current))
    
    # 只处理 code 部分
    result_parts = []
    for typ, content in parts:
        if typ == 'str':
            result_parts.append(content)
        else:
            simplified = content
            
            # 先处理 sizeof
            simplified = re.sub(r'sizeof\([^)]+\)', '64', simplified)
            
            # 处理 static_cast
            simplified = re.sub(r'static_cast<[^>]+>\([^)]+\)', '1024', simplified)
            
            # 处理 DELETE_A 和 FREE_A
            simplified = re.sub(r'DELETE_A\(\w+\)', '(void)0', simplified)
            simplified = re.sub(r'FREE_A\(\w+\)', '(void)0', simplified)
            
            # 处理 std::to_string - 特殊处理：匹配到完整括号
            while 'std::to_string(' in simplified:
                # 找到 std::to_string( 的位置
                start = simplified.find('std::to_string(')
                if start == -1:
                    break
                # 从 '(' 后开始找对应的 ')'
                paren_start = start + len('std::to_string')
                paren_count = 0
                end = paren_start
                for i in range(paren_start, len(simplified)):
                    ch = simplified[i]
                    if ch == '(':
                        paren_count += 1
                    elif ch == ')':
                        paren_count -= 1
                        if paren_count == 0:
                            end = i + 1
                            break
                # 替换整个 std::to_string(...)
                replacement = 'std::to_string(1024)'
                new_simplified = simplified[:start] + replacement + simplified[end:]
                # 如果替换后没有变化（已经是 std::to_string(1024)），跳出循环
                if new_simplified == simplified:
                    break
                simplified = new_simplified
            
            # 处理指针函数调用 obj->method()
            simplified = re.sub(r'\w+->\w+\([^)]*\)', '0', simplified)
            
            # 处理指针字段访问 obj->field
            simplified = re.sub(r'\w+->\w+', '0', simplified)
            
            # 处理指针解引用 *ptr
            simplified = re.sub(r'\*\w+', 'nullptr', simplified)
            
            # 处理简单变量（排除关键字）
            keywords = ['std', 'to_string', 'sizeof', 'ErrorCode', 'RT_ERROR', 'true', 'false', 'nullptr',
                        'uint64_t', 'int', 'size_t', 'uint32_t', 'uint8_t', 'char', 'void', 'bool', 'DELETE_A', 'FREE_A']
            vars_found = re.findall(r'\b([a-zA-Z_][a-zA-Z0-9_]*)\b', simplified)
            for v in vars_found:
                if v not in keywords:
                    simplified = re.sub(rf'\b{re.escape(v)}\b', '1024', simplified)
            
            result_parts.append(simplified)
    
    return ''.join(result_parts)

def generate_header():
    return '''/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * PR #1684 ErrMsg 上报整改验证 - 全覆盖测试
 */

#include <gtest/gtest.h>
#include <string>
#include <iostream>
#include <inttypes.h>
#include "error_manager.h"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "error_codes/rt_error_codes.h"

using namespace cce::runtime;

class ErrMsgRealTest : public ::testing::Test {
protected:
    void SetUp() override {
        ErrorManager::GetInstance().Init("/mnt/workspace/gitCode/cann-fork/runtime/src/dfx/");
        ErrorManager::GetInstance().ClearErrorMsgContainer(0);
    }
    void TearDown() override {
        ErrorManager::GetInstance().ClearErrorMsgContainer(0);
    }
    std::string GetAndPrintErrMsg() {
        std::string err_msg = ErrorManager::GetInstance().GetErrorMessage();
        std::cout << "\\n========== ErrMsg Output ==========\\n" << err_msg << "\\n===================================\\n" << std::endl;
        return err_msg;
    }
};

'''

def generate_test(item, idx):
    filepath = item['file']
    line = item['line']
    macro = item['macro']
    raw = item['raw']
    params = item.get('params', [])
    errcode = item['errcode']
    
    # 修正 UNKNOWN 错误码
    if errcode == 'UNKNOWN':
        if macro in ['RT_LOG_INNER_MSG', 'ERROR_RETURN_MSG_INNER', 'ERROR_GOTO_MSG_INNER']:
            errcode = 'EE9999'
        elif macro == 'NULL_PTR_RETURN_MSG_OUTER':
            errcode = 'EE1004'
        else:
            errcode = 'EE9999'  # 默认使用 EE9999
    
    fn = os.path.basename(filepath)
    fn_short = fn.replace('.cc', '').replace('.', '_')
    test_name = f"{errcode}_{fn_short}_{line}_{idx}"
    
    raw_comment = raw.replace('\n', '\n//    ')
    
    test_code = f'''// {errcode}: {filepath}:{line} - {macro}
// Original call:
//    {raw_comment}
TEST_F(ErrMsgRealTest, {test_name}) {{
    std::cout << "\\n[Test] {errcode} at {filepath}:{line}" << std::endl;
    
'''
    
    if macro == 'COND_RETURN_AND_MSG_OUTER':
        if len(params) >= 4:
            fmt_args_str = ', '.join([simplify_expr(p) for p in params[3:]])
        else:
            fmt_args_str = '"test"'
        test_code += f'''    auto test_func = [&]() -> rtError_t {{
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::{errcode}, {fmt_args_str});
        return RT_ERROR_NONE;
    }};
    rtError_t ret = test_func();
    
'''
    
    elif macro == 'COND_PROC_RETURN_AND_MSG_OUTER':
        if len(params) >= 5:
            proc = simplify_expr(params[3])
            fmt_args_str = ', '.join([simplify_expr(p) for p in params[4:]])
        else:
            proc = '(void)0'
            fmt_args_str = '"test"'
        test_code += f'''    auto test_func = [&]() -> rtError_t {{
        COND_PROC_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::{errcode}, {proc}, {fmt_args_str});
        return RT_ERROR_NONE;
    }};
    rtError_t ret = test_func();
    
'''
    
    elif macro == 'COND_GOTO_MSG_OUTER':
        if len(params) >= 6:
            fmt_args_str = ', '.join([simplify_expr(p) for p in params[5:]])
        else:
            fmt_args_str = '"test"'
        test_code += f'''    rtError_t err_ret = RT_ERROR_NONE;
    auto test_func = [&]() -> rtError_t {{
        COND_GOTO_MSG_OUTER(true, test_label, err_ret, RT_ERROR_INVALID_VALUE, ErrorCode::{errcode}, {fmt_args_str});
        test_label:
        return RT_ERROR_NONE;
    }};
    rtError_t ret = test_func();
    
'''
    
    elif macro == 'NULL_PTR_RETURN_MSG_OUTER':
        test_code += '''    auto test_func = [&]() -> rtError_t {
        NULL_PTR_RETURN_MSG_OUTER(nullptr, RT_ERROR_INVALID_VALUE);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
'''

    elif macro == 'RT_LOG_OUTER_MSG_IMPL':
        # 合并所有参数
        if len(params) >= 2:
            # 获取所有参数（从 params[1] 开始）
            all_args = [simplify_expr(p) for p in params[1:]]
            fmt_args_str = ', '.join(all_args)
        else:
            fmt_args_str = '"test"'
        test_code += f'''    RT_LOG_OUTER_MSG_IMPL(ErrorCode::''' + errcode + ''', ''' + fmt_args_str + ''');
    
'''
    
    elif macro == 'RT_LOG_INNER_MSG':
        # 处理 PRIx64 等宏
        if 'PRIx64' in raw or 'PRIu64' in raw or 'PRId64' in raw:
            msg_parts = re.findall(r'"[^"]*"|PRIx64|PRIu64|PRId64', raw)
            msg_template_cpp = ' '.join(msg_parts)
            pri_count = msg_template_cpp.count('PRIx64') + msg_template_cpp.count('PRIu64') + msg_template_cpp.count('PRId64')
            regular_count = len(re.findall(r'%[#]?[udsfx]', msg_template_cpp))
            placeholder_count = pri_count + regular_count
        else:
            msg_match = re.search(r'"([^"]+)"', raw)
            msg_template_cpp = '"' + (msg_match.group(1) if msg_match else 'test') + '"'
            placeholder_count = len(re.findall(r'%[#]?[udsfx]', msg_template_cpp))
        
        args = ', '.join(['0'] * placeholder_count) if placeholder_count else ''
        test_code += f'''    RT_LOG_INNER_MSG(RT_LOG_ERROR, {msg_template_cpp}{', ' + args if args else ''});
    
'''
    
    elif macro == 'ERROR_RETURN_MSG_INNER':
        if len(params) >= 2:
            # 检查是否有字符串拼接
            msg_param = params[1] if len(params) > 1 else '"test"'
            if '+' in msg_param or 'std::to_string' in msg_param:
                msg_args = simplify_expr(msg_param)
            else:
                # 简单消息模板
                msg_match = re.search(r'"([^"]+)"', msg_param)
                msg_template = msg_match.group(1) if msg_match else 'test'
                placeholders = re.findall(r'%[#]?[udsfx]', msg_template)
                args = ', '.join(['0'] * len(placeholders)) if placeholders else ''
                if args:
                    msg_args = f'"{msg_template}", {args}'
                else:
                    msg_args = f'"{msg_template}"'
        else:
            msg_args = '"test"'
        
        test_code += f'''    auto test_func = [&]() -> rtError_t {{
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, {msg_args});
        return RT_ERROR_NONE;
    }};
    rtError_t ret = test_func();
    
'''
    
    elif macro == 'ERROR_GOTO_MSG_INNER':
        if len(params) >= 3:
            msg_param = params[2]
            if '+' in msg_param or 'std::to_string' in msg_param:
                msg_args = simplify_expr(msg_param)
            else:
                msg_match = re.search(r'"([^"]+)"', msg_param)
                msg_template = msg_match.group(1) if msg_match else 'test'
                placeholders = re.findall(r'%[#]?[udsfx]', msg_template)
                args = ', '.join(['0'] * len(placeholders)) if placeholders else ''
                if args:
                    msg_args = f'"{msg_template}", {args}'
                else:
                    msg_args = f'"{msg_template}"'
        else:
            msg_args = '"test"'
        
        test_code += f'''    auto test_func = [&]() -> rtError_t {{
        ERROR_GOTO_MSG_INNER(RT_ERROR_INVALID_VALUE, test_label, {msg_args});
        test_label:
        return RT_ERROR_NONE;
    }};
    rtError_t ret = test_func();
    
'''
    
    else:
        test_code += '''    // Unsupported macro
    
'''
    
    test_code += '''    std::string err_msg = GetAndPrintErrMsg();
'''
    test_code += f'    EXPECT_TRUE(err_msg.find("{errcode}") != std::string::npos);\n'
    test_code += '}\n\n'
    
    return test_code

def main():
    with open('/tmp/pr1684_full_calls_v2.json') as f:
        data = json.load(f)
    
    print(f"加载条目: {len(data)}")
    
    errcode_stats = {}
    for item in data:
        ec = item['errcode']
        errcode_stats[ec] = errcode_stats.get(ec, 0) + 1
    print(f"错误码分布: {errcode_stats}")
    
    code = generate_header()
    for idx, item in enumerate(data):
        test_code = generate_test(item, idx)
        code += test_code
    
    with open(OUTPUT, 'w') as f:
        f.write(code)
    
    print(f"生成测试: {len(data)}")
    print(f"输出: {OUTPUT}")

if __name__ == '__main__':
    main()