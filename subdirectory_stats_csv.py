#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
子目录代码量统计脚本（优化CSV格式）
分析指定目录下每个子文件夹的代码量，生成格式化的CSV文件
"""

import os
import sys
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

def count_lines_file(filepath):
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            return len(f.readlines())
    except:
        return 0

def count_chars_file(filepath):
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            return len(f.read())
    except:
        return 0

def analyze_subdirectory(directory):
    if not os.path.exists(directory):
        print("错误：目录不存在: " + directory)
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

    for root, dirs, files in os.walk(directory):
        for file in files:
            filepath = os.path.join(root, file)
            
            if file.startswith('.'):
                continue
                
            ext = os.path.splitext(file)[1].lower()
            
            if ext in CODE_EXTENSIONS:
                lines = count_lines_file(filepath)
                chars = count_chars_file(filepath)
                file_type = CODE_EXTENSIONS[ext]
                
                results['files'] += 1
                results['lines'] += lines
                results['chars'] += chars
                
                results['by_type'][file_type]['files'] += 1
                results['by_type'][file_type]['lines'] += lines
                results['by_type'][file_type]['chars'] += chars

    return results

def main():
    if len(sys.argv) < 2:
        print("用法: python subdirectory_stats_csv.py <目录路径> [输出文件路径]")
        print("示例: python subdirectory_stats_csv.py D:\\runtime\\runtime\\src\\runtime\\feature\\src")
        print("默认输出文件: code_stats.csv")
        sys.exit(1)

    directory = sys.argv[1]
    
    if len(sys.argv) >= 3:
        output_file = sys.argv[2]
    else:
        output_file = "code_stats.csv"
    
    print("正在分析目录: " + directory)
    print()
    
    analysis = {}
    
    for item in os.listdir(directory):
        item_path = os.path.join(directory, item)
        
        if not os.path.isdir(item_path):
            continue
        
        if item.startswith('.'):
            continue
        
        result = analyze_subdirectory(item_path)
        if result:
            analysis[item_path] = result
    
    if analysis:
        try:
            with open(output_file, 'w', encoding='utf-8', newline='') as f:
                # 写入标题行
                f.write("子目录代码量统计报告\n")
                f.write("=" * 100 + "\n\n")
                
                # 写入主表标题
                f.write("排名,子目录路径,文件数,代码行数,字符数,平均行/文件,平均字符/文件,代码行占比(%),字符数占比(%)\n")
                
                # 计算总数
                total_files = sum(data['files'] for data in analysis.values())
                total_lines = sum(data['lines'] for data in analysis.values())
                total_chars = sum(data['chars'] for data in analysis.values())
                
                # 按行数排序
                sorted_dirs = sorted(analysis.items(), key=lambda x: x[1]['lines'], reverse=True)
                
                # 写入数据行
                for rank, (dir_path, data) in enumerate(sorted_dirs, 1):
                    avg_lines = data['files'] / data['files'] if data['files'] > 0 else 0
                    avg_chars = data['chars'] / data['files'] if data['files'] > 0 else 0
                    line_percent = (data['lines'] / total_lines * 100) if total_lines > 0 else 0
                    char_percent = (data['chars'] / total_chars * 100) if total_chars > 0 else 0
                    
                    f.write(str(rank) + "," + dir_path + "," + str(data['files']) + "," + 
                           str(data['lines']) + "," + str(data['chars']) + "," + 
                           str(round(avg_lines, 1)) + "," + str(round(avg_chars, 1)) + "," + 
                           str(round(line_percent, 2)) + "," + str(round(char_percent, 2)) + "\n")
                
                # 写入空行
                f.write("\n")
                
                # 写入总计行
                total_avg_lines = total_lines / len(analysis) if len(analysis) > 0 else 0
                total_avg_chars = total_chars / len(analysis) if len(analysis) > 0 else 0
                
                f.write("总计," + str(len(analysis)) + "," + str(total_files) + "," + str(total_lines) + "," + str(total_chars) + "," + 
                       str(round(total_avg_lines, 1)) + "," + str(round(total_avg_chars, 1)) + 
                       ",100.00,100.00\n")
                
                # 写入空行
                f.write("\n")
                
                # 写入文件类型统计
                f.write("按文件类型统计\n")
                f.write("-" * 100 + "\n\n")
                f.write("文件类型,文件数,代码行数,字符数,平均行/文件,平均字符/文件\n")
                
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
                
                # 写入文件类型数据
                for file_type, data in sorted(total_by_type.items()):
                    avg_lines = data['lines'] / data['files'] if data['files'] > 0 else 0
                    avg_chars = data['chars'] / data['files'] if data['files'] > 0 else 0
                    
                    f.write(file_type + "," + str(data['files']) + "," + str(data['lines']) + "," + str(data['chars']) + "," + 
                           str(round(avg_lines, 1)) + "," + str(round(avg_chars, 1)) + "\n")
                
                # 写入空行
                f.write("\n")
                
                # 写入统计摘要
                f.write("统计摘要\n")
                f.write("-" * 100 + "\n\n")
                f.write("总子目录数," + str(len(analysis)) + "\n")
                f.write("总文件数," + str(total_files) + "\n")
                f.write("总代码行数," + str(total_lines) + "\n")
                f.write("总字符数," + str(total_chars) + "\n")
                f.write("平均代码行数/目录," + str(round(total_avg_lines, 1)) + "\n")
                f.write("平均字符数/目录," + str(round(total_avg_chars, 1)) + "\n")
                f.write("平均代码行数/文件," + str(round(total_lines / total_files, 1)) + "\n")
                f.write("平均字符数/文件," + str(round(total_chars / total_files, 1)) + "\n")
            
            print("成功生成CSV文件: " + output_file)
            print()
            print("=" * 80)
            print("文件信息：")
            print("  - 文件名: " + output_file)
            print("  - 文件大小: " + str(os.path.getsize(output_file)) + " 字节")
            print()
            print("CSV文件包含以下数据表：")
            print("  1. 子目录代码量统计（按代码行数排名）")
            print("  2. 按文件类型统计")
            print("  3. 统计摘要")
            print()
            print("前5名子目录代码量排名：")
            for rank, (dir_path, data) in enumerate(sorted_dirs[:5], 1):
                print(f"  {rank}. {dir_path}: {data['lines']} 行 ({round(data['lines']/total_lines*100, 1)}%)")
            print()
            print("可以使用Excel打开CSV文件，数据已按逗号分隔")
            
        except Exception as e:
            print("生成CSV文件失败: " + str(e))
    else:
        print("没有找到可分析的子目录")

if __name__ == "__main__":
    main()
