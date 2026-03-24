#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
子目录代码量统计脚本
分析指定目录下每个子文件夹的代码量，输出表格
"""

import os
import sys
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

def analyze_subdirectory(directory):
    """分析子目录的代码量"""
    if not os.path.exists(directory):
        print(f"错误：目录不存在: {directory}")
        return None

    results = {
        'files': 0,
        'lines': 0,
        'chars': 0,
        'by_type': defaultdict(lambda: {
            'files': 0,
            'lines': 0,
            'chars': 0
        })
    }

    # 遍历子目录
    for item in os.listdir(directory):
        item_path = os.path.join(directory, item)
        
        # 只处理子目录
        if not os.path.isdir(item_path):
            continue
        
        # 跳过隐藏目录
        if item.startswith('.'):
            continue
        
        # 遍历子目录中的文件
        for root, dirs, files in os.walk(item_path):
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
                    
                    results['files'] += 1
                    results['lines'] += lines
                    results['chars'] += chars
                    
                    results['by_type'][CODE_EXTENSIONS[ext]]['files'] += 1
                    results['by_type'][CODE_EXTENSIONS[ext]]['lines'] += lines
                    results['by_type'][CODE_EXTENSIONS[ext]]['chars'] += chars

    return results

def print_table(analysis):
    """打印统计表格"""
    if not analysis:
        print("没有统计数据")
        return

    print("\n" + "=" * 120)
    print("子目录代码量统计报告")
    print("=" * 120)
    print()

    # 按行数排序
    sorted_dirs = sorted(analysis.items(), key=lambda x: x[1]['lines'], 
                    reverse=True)

    # 打印表头
    print(f"{'子目录':<25} {'文件数':<10} {'代码行数':<15} {'字符数':<15} {'平均行/文件':<15} {'平均字符/文件':<15}")
    print("-" * 120)

    # 打印每个子目录的统计
    for dir_name, data in sorted_dirs:
        avg_lines = data['lines'] / data['files'] if data['files'] > 0 else 0
        avg_chars = data['chars'] / data['files'] if data['files'] > 0 else 0
        
        print(f"{dir_name:<25} {data['files']:<10} {data['lines']:<15,} {data['chars']:<15,} {avg_lines:<15.1f} {avg_chars:<15.1f}")

    print()
    print("=" * 120)
    print()

    # 打印总计
    total_files = sum(data['files'] for data in analysis.values())
    total_lines = sum(data['lines'] for data in analysis.values())
    total_chars = sum(data['chars'] for data in analysis.values())
    total_dirs = len(analysis)

    print(f"{'总计':<25} {total_files:<10} {total_lines:<15,} {total_chars:<15,} {total_lines/total_files if total_files > 0 else 0:<15.1f} {total_chars/total_files if total_files > 0 else 0:<15.1f}")
    print("=" * 120)
    print()

    # 打印按文件类型统计
    print("按文件类型统计：")
    print("-" * 120)
    
    # 汇总所有目录的文件类型统计
    total_by_type = defaultdict(lambda: {
        'files': 0,
        'lines': 0,
        'chars': 0
    })
    
    for dir_data in analysis.values():
        for file_type, type_data in dir_data['by_type'].items():
            total_by_type[file_type]['files'] += type_data['files']
            total_by_type[file_type]['lines'] += type_data['lines']
            total_by_type[file_type]['chars'] += type_data['chars']
    
    print(f"{'文件类型':<25} {'文件数':<10} {'代码行数':<15} {'字符数':<15}")
    print("-" * 120)
    
    for file_type, data in sorted(total_by_type.items()):
        print(f"{file_type:<25} {data['files']:<10} {data['lines']:<15,} {data['chars']:<15,}")
    
    print()
    print("=" * 120)

def main():
    if len(sys.argv) < 2:
        print("用法: python subdirectory_stats.py <目录路径>")
        print("示例: python subdirectory_stats.py D:\\runtime\\runtime\\src\\runtime")
        sys.exit(1)

    directory = sys.argv[1]
    
    print(f"正在分析目录: {directory}")
    print()
    
    # 分析每个子目录
    analysis = {}
    
    for item in os.listdir(directory):
        item_path = os.path.join(directory, item)
        
        # 只处理子目录
        if not os.path.isdir(item_path):
            continue
        
        # 跳过隐藏目录
        if item.startswith('.'):
            continue
        
        # 分析子目录
        result = analyze_subdirectory(item_path)
        if result:
            analysis[item] = result
    
    if analysis:
        print_table(analysis)
    else:
        print("没有找到可分析的子目录")

if __name__ == "__main__":
    main()
