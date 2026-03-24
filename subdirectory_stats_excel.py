#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
子目录代码量统计脚本（Excel输出版）
分析指定目录下每个子文件夹的代码量，生成Excel表格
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

    # 使用os.walk递归遍历子目录下的所有文件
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
                
                results['files'] += 1
                results['lines'] += lines
                results['chars'] += chars
                
                results['by_type'][file_type]['files'] += 1
                results['by_type'][file_type]['lines'] += lines
                results['by_type'][file_type]['chars'] += chars

    return results

def generate_excel(directory, analysis, output_file):
    """生成Excel文件"""
    try:
        import xlsxwriter
        from xlsxwriter import Workbook
    except ImportError:
        print("错误：需要安装openpyxl库")
        print("安装命令：pip install openpyxl")
        return False

    # 创建工作簿
    wb = Workbook()
    ws = wb.active
    ws.title = "代码量统计"

    # 写入标题
    headers = ['子目录', '文件数', '代码行数', '字符数', '平均行/文件', '平均字符/文件']
    ws.append_row(headers)

    # 设置标题样式
    header_format = wb.add_format({
        'bold': True,
        'font_size': 12,
        'bg_color': '4472C4',
        'font_color': 'FFFFFF',
        'border': 1,
        'align': 'center'
    })

    # 设置数据样式
    data_format = wb.add_format({
        'font_size': 11,
        'border': 1,
        'align': 'center',
        'num_format': '#,##0'
    })

    # 设置标题行样式
    for col in range(1, len(headers) + 1):
        ws.cell(1, col, header_format)

    # 按行数排序
    sorted_dirs = sorted(analysis.items(), key=lambda x: x[1]['lines'], 
                    reverse=True)

    # 写入数据
    for dir_name, data in sorted_dirs:
        avg_lines = data['lines'] / data['files'] if data['files'] > 0 else 0
        avg_chars = data['chars'] / data['files'] if data['files'] > 0 else 0
        
        row = [
            dir_name,
            data['files'],
            data['lines'],
            data['chars'],
            round(avg_lines, 2),
            round(avg_chars, 2)
        ]
        ws.append_row(row)

    # 设置列宽
    ws.column_dimensions['A'].width = 25
    ws.column_dimensions['B'].width = 12
    ws.column_dimensions['C'].width = 18
    ws.column_dimensions['D'].width = 18
    ws.column_dimensions['E'].width = 18
    ws.column_dimensions['F'].width = 18

    # 冻结行
    ws.append_row([])
    
    # 写入总计
    total_files = sum(data['files'] for data in analysis.values())
    total_lines = sum(data['lines'] for data in analysis.values())
    total_chars = sum(data['chars'] for data in analysis.values())
    total_dirs = len(analysis)
    
    total_avg_lines = total_lines / total_dirs if total_dirs > 0 else 0
    total_avg_chars = total_chars / total_dirs if total_dirs > 0 else 0
    
    ws.append_row(['总计', total_files, total_lines, total_chars, 
                    round(total_avg_lines, 2), round(total_avg_chars, 2)])
    
    # 设置总计行样式
    ws.merge_range('A' + str(len(sorted_dirs) + 3), 
                   'F' + str(len(sorted_dirs) + 3), 
                   header_format)

    # 创建按文件类型统计的工作表
    ws2 = wb.create_sheet('按文件类型统计')
    ws2.title = "按文件类型统计"

    # 写入标题
    type_headers = ['文件类型', '文件数', '代码行数', '字符数']
    ws2.append_row(type_headers)

    # 设置标题样式
    for col in range(1, len(type_headers) + 1):
        ws2.cell(1, col, header_format)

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
    
    # 写入按文件类型统计
    for file_type, data in sorted(total_by_type.items()):
        ws2.append_row([file_type, data['files'], data['lines'], data['chars']])

    # 设置列宽
    ws2.column_dimensions['A'].width = 25
    ws2.column_dimensions['B'].width = 12
    ws2.column_dimensions['C'].width = 18
    ws2.column_dimensions['D'].width = 18

    # 保存文件
    try:
        wb.save(output_file)
        print("成功生成Excel文件: " + output_file)
        return True
    except Exception as e:
        print("保存Excel文件失败: " + str(e))
        return False

def main():
    if len(sys.argv) < 2:
        print("用法: python subdirectory_stats_excel.py <目录路径> [输出文件路径]")
        print("示例: python subdirectory_stats_excel.py D:\\runtime\\runtime\\src\\runtime\\feature\\src")
        print("默认输出文件: code_stats.xlsx")
        sys.exit(1)

    directory = sys.argv[1]
    
    # 设置输出文件路径
    if len(sys.argv) >= 3:
        output_file = sys.argv[2]
    else:
        output_file = "code_stats.xlsx"
    
    print("正在分析目录: " + directory)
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
        # 生成Excel文件
        success = generate_excel(directory, analysis, output_file)
        
        if success:
            print()
            print("=" * 80)
            print("Excel文件生成成功！")
            print("=" * 80)
            print()
            print("文件信息：")
            print("  - 文件名: " + output_file)
            print("  - 包含工作表:")
            print("    1. 子目录代码量统计（按代码行数排序）")
            print("    2. 按文件类型统计")
            print()
            print("可以使用Excel打开文件查看详细统计")
            print()
            print("子目录代码量排名（前5名）：")
            sorted_dirs = sorted(analysis.items(), key=lambda x: x[1]['lines'], reverse=True)
            for i, (dir_name, data) in enumerate(sorted_dirs[:5]):
                print(f"  {i+1}. {dir_name}: {data['lines']:,} 行")
    else:
        print("没有找到可分析的子目录")

if __name__ == "__main__":
    main()
