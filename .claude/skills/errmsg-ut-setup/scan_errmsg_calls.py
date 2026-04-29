#!/usr/bin/env python3
"""
扫描所有 PR #1684 涉及文件，获取完整的宏调用信息（含源文件绝对行号）。
"""
import os
import re
import json

REPO = '/mnt/workspace/gitCode/cann-fork/runtime'

FILES = [
    'src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc',
    'src/runtime/core/src/kernel/args/para_convertor.cc',
    'src/runtime/core/src/kernel/binary_loader.cc',
    'src/runtime/core/src/kernel/elf.cc',
    'src/runtime/core/src/kernel/program.cc',
    'src/runtime/core/src/kernel/kernel_utils.cc',
    'src/runtime/core/src/launch/aicpu_stars.cc',
    'src/runtime/core/src/launch/aicpu_starsv2.cc',
    'src/runtime/core/src/launch/cmo_barrier_common.cc',
    'src/runtime/core/src/launch/cmo_barrier_stars.cc',
    'src/runtime/core/src/launch/label.cc',
    'src/runtime/core/src/launch/label_common.cc',
    'src/runtime/core/src/launch/label_stars.cc',
    'src/runtime/core/src/stream/coprocessor_stream.cc',
    'src/runtime/core/src/stream/stream.cc',
    'src/runtime/core/src/stream/stream_sqcq_manage.cc',
    'src/runtime/core/src/stream/tsch_stream.cc',
    'src/runtime/feature/aclgraph/capture_model.cc',
    'src/runtime/feature/aclgraph/capture_model_utils.cc',
    'src/runtime/feature/aclgraph/event_capture.cc',
    'src/runtime/feature/fusion/fusion_c.cc',
    'src/runtime/feature/model/model.cc',
    'src/runtime/feature/model/model_rebuild.cc',
]

MACROS = [
    'COND_RETURN_AND_MSG_OUTER',
    'NULL_PTR_RETURN_MSG_OUTER',
    'COND_PROC_RETURN_AND_MSG_OUTER',
    'COND_GOTO_MSG_OUTER',
    'RT_LOG_INNER_MSG',
    'ERROR_RETURN_MSG_INNER',
    'ERROR_GOTO_MSG_INNER',
    'RT_LOG_OUTER_MSG_IMPL',
]

def split_params_smart(params_str):
    """智能分割参数"""
    params = []
    current = ''
    paren_depth = 0
    in_string = False
    string_char = None
    
    for i, ch in enumerate(params_str):
        if not in_string:
            if ch in ('"', "'"):
                in_string = True
                string_char = ch
                current += ch
            elif ch == '(':
                paren_depth += 1
                current += ch
            elif ch == ')':
                paren_depth -= 1
                current += ch
            elif ch == ',' and paren_depth == 0:
                params.append(current.strip())
                current = ''
            else:
                current += ch
        else:
            current += ch
            if ch == string_char and (i > 0 and params_str[i-1] != '\\'):
                in_string = False
                string_char = None
    
    if current.strip():
        params.append(current.strip())
    
    return params

def scan_file(filepath):
    full_path = os.path.join(REPO, filepath)
    if not os.path.exists(full_path):
        return []
    
    with open(full_path) as f:
        lines = f.readlines()
    
    results = []
    i = 0
    
    while i < len(lines):
        line = lines[i]
        
        for macro in MACROS:
            pattern = rf'{macro}\s*\('
            if re.search(pattern, line):
                # 提取完整宏调用（改进策略：只读取到语句结束）
                j = i
                full_call = []
                
                while j < len(lines):
                    current_line = lines[j]
                    full_call.append(current_line)
                    
                    # 检查是否是语句结束（以 ; 结尾，且不在字符串内部）
                    stripped = current_line.strip()
                    if stripped.endswith(';') or stripped.endswith(');'):
                        # 简单判断：如果行以 ; 结束，认为是宏调用结束
                        break
                    
                    # 最多读取 20 行（防止读取过多）
                    if j - i >= 20:
                        break
                    
                    j += 1
                
                full_call_str = ''.join(full_call).strip()
                
                # 提取错误码
                errcode_match = re.search(r'ErrorCode::(\w+)', full_call_str)
                errcode = errcode_match.group(1) if errcode_match else 'UNKNOWN'
                
                # 提取参数（只提取宏调用内的参数，不包含后续代码）
                param_match = re.search(rf'{macro}\s*\((.+?)\);', full_call_str, re.DOTALL)
                if param_match:
                    params = split_params_smart(param_match.group(1))
                else:
                    # 尝试另一种匹配
                    param_match = re.search(rf'{macro}\s*\(([^)]+(?:\([^)]*\)[^)]*)*)\)', full_call_str, re.DOTALL)
                    if param_match:
                        params = split_params_smart(param_match.group(1))
                    else:
                        params = []
                
                results.append({
                    'file': filepath,
                    'line': i + 1,
                    'macro': macro,
                    'errcode': errcode,
                    'raw': full_call_str,
                    'params': params
                })
                
                i = j
                break
        
        i += 1
    
    return results

def main():
    all_calls = []
    
    for filepath in FILES:
        calls = scan_file(filepath)
        all_calls.extend(calls)
        if calls:
            print(f"{os.path.basename(filepath)}: {len(calls)}")
    
    print(f"\n总数: {len(all_calls)}")
    
    # 按错误码统计
    stats = {}
    for c in all_calls:
        ec = c['errcode']
        stats[ec] = stats.get(ec, 0) + 1
    print(f"错误码分布: {stats}")
    
    # 保存 JSON
    with open('/tmp/pr1684_full_calls_v2.json', 'w') as f:
        json.dump(all_calls, f, indent=2)
    
    print(f"保存: /tmp/pr1684_full_calls_v2.json")
    
    # 显示跨行宏示例
    print("\n跨行宏示例:")
    for c in all_calls:
        raw = c['raw']
        if '\n' in raw or len(raw) > 200:
            print(f"  {c['file']}:{c['line']}")
            print(f"    raw length: {len(raw)}")
            break

if __name__ == '__main__':
    main()