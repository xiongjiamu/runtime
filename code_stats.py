#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
代码量统计脚本
分析指定目录下的代码量，按文件类型分类统计
"""

import os
import sys
import csv
from pathlib import Path
from collections import defaultdict

# 代码文件扩展名
CODE_EXTENSIONS = {
    '.h': 'C Header',
    '.hpp': 'C++ Header',
    '.c': 'C Source',
    '.cc': 'C++ Source',
    '.cpp': 'C++ Source',
    '.h.in': 'C Header Template',
    '.hpp.in': 'C++ Header Template',
    '.c.in': 'C Source Template',
    '.cc.in': 'C++ Source Template',
    '.cpp.in': 'C++ Source Template',
}

def count_lines(filepath):
    """统计文件的行数"""
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            return len(f.readlines())
    except:
        return 0

def count_chars(filepath):
    """统计文件的字符数"""
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            return len(f.read())
    except:
        return 0

def analyze_directory(directory):
    """分析目录下的代码文件"""
    if not os.path.exists(directory):
        print(f"错误：目录不存在: {directory}")
        return None

    results = defaultdict(lambda: {
        'files': 0,
        'lines': 0,
        'chars': 0,
        'details': []
    })

    subdirs = defaultdict(lambda: {
        'files': [],
        'total_lines': 0,
        'total_chars': 0
    })

    total_files = 0
    total_lines = 0
    total_chars = 0

    # 遍历目录
    for root, dirs, files in os.walk(directory):
        for file in files:
            filepath = os.path.join(root, file)
            
            # 跳过隐藏文件
            if file.startswith('.'):
                continue
                
            # 获取文件扩展名
            ext = os.path.splitext(file)[1].lower()
            
            # 只统计代码文件
            if ext in CODE_EXTENSIONS:
                lines = count_lines(filepath)
                chars = count_chars(filepath)
                file_type = CODE_EXTENSIONS[ext]
                
                results[file_type]['files'] += 1
                results[file_type]['lines'] += lines
                results[file_type]['chars'] += chars
                results[file_type]['details'].append({
                    'file': file,
                    'path': os.path.relpath(filepath, directory),
                    'lines': lines,
                    'chars': chars
                })
                
                total_files += 1
                total_lines += lines
                total_chars += chars

                # 按子目录统计
                rel_path = os.path.relpath(root, directory)
                subdirs[rel_path]['files'].append({
                    'file': file,
                    'lines': lines,
                    'chars': chars
                })
                subdirs[rel_path]['total_lines'] += lines
                subdirs[rel_path]['total_chars'] += chars

    return {
        'by_type': dict(results),
        'by_subdir': dict(subdirs),
        'total': {
            'files': total_files,
            'lines': total_lines,
            'chars': total_chars
        }
    }

def save_to_csv(analysis, output_file, base_path):
    """保存统计结果到CSV文件"""
    if not analysis:
        print("没有统计数据")
        return

    with open(output_file, 'w', encoding='utf-8-sig', newline='') as f:
        writer = csv.writer(f)
        
        writer.writerow(['子目录', '文件名', '代码行数', '字符数'])
        
        for subdir, data in sorted(analysis['by_subdir'].items()):
            full_path = os.path.join(base_path, subdir) if subdir != '.' else base_path
            rel_path = os.path.relpath(full_path, 'D:\\runtime')
            for file_info in sorted(data['files'], key=lambda x: x['lines'], reverse=True):
                writer.writerow([rel_path, file_info['file'], file_info['lines'], file_info['chars']])
    
    print(f"结果已保存到: {output_file}")

def print_table(analysis):
    """打印统计表格"""
    if not analysis:
        print("没有统计数据")
        return

    print("\n" + "="*100)
    print("代码量统计报告")
    print("="*100)
    print()

    # 打印按类型统计
    print("按文件类型统计：")
    print("-" * 100)
    
    print(f"{'文件类型':<20} {'文件数':<10} {'代码行数':<15} {'字符数':<15}")
    print("-" * 100)
    
    for file_type, data in sorted(analysis['by_type'].items()):
        print(f"{file_type:<20} {data['files']:<10} {data['lines']:<15,} {data['chars']:<15,}")
    
    print()
    print("-" * 100)
    
    # 打印总计
    print(f"{'总计':<20} {analysis['total']['files']:<10} {analysis['total']['lines']:<15,} {analysis['total']['chars']:<15,}")
    print("="*100)
    print()

    # 打印按子目录统计
    print("按子目录统计：")
    print("-" * 100)
    
    for subdir, data in sorted(analysis['by_subdir'].items()):
        print(f"\n{subdir}:")
        print("-" * 100)
        print(f"{'文件名':<50} {'代码行数':<15} {'字符数':<15}")
        print("-" * 100)
        
        for file_info in sorted(data['files'], key=lambda x: x['lines'], reverse=True):
            print(f"  {file_info['file']:<48} {file_info['lines']:>6,}行 {file_info['chars']:>10,}字符")
        
        print()
        print(f"  子目录总计: {len(data['files'])}个文件, {data['total_lines']:,}行, {data['total_chars']:,}字符")
        print()
    
    print("="*100)

def main():
    if len(sys.argv) < 2:
        print("用法: python code_stats.py <目录路径>")
        print("示例: python code_stats.py D:\\runtime\\runtime\\src\\runtime")
        sys.exit(1)

    directory = sys.argv[1]
    
    print(f"正在分析目录: {directory}")
    print()
    
    analysis = analyze_directory(directory)
    
    if analysis:
        print_table(analysis)
        output_file = os.path.join(os.path.dirname(directory), 'code_stats.csv')
        save_to_csv(analysis, output_file, directory)

if __name__ == "__main__":
    main()
