import re
import sys

def refactor_file(filename):
    with open(filename, 'r') as f:
        content = f.read()
    
    # 替换 char *configPath 为 std::string configPath
    content = re.sub(r'char \*configPath = ', 'std::string configPath = ', content)
    
    lines = content.split('\n')
    new_lines = []
    
    for i, line in enumerate(lines):
        # 检查是否是 TestFailureHelper 调用且超过120字符
        if 'TestFailureHelper(' in line and len(line) > 120:
            # 提取 TestFailureHelper 调用
            match = re.match(r'(\s*)TestFailureHelper\((.*?),\s*(.*?),\s*(.*?)\);', line)
            if match:
                indent = match.group(1)
                json_data = match.group(2)
                config_path = match.group(3)
                error_code = match.group(4)
                
                # 分成3行
                new_lines.append(f'{indent}TestFailureHelper(')
                new_lines.append(f'{indent}    {json_data},')
                new_lines.append(f'{indent}    {config_path},')
                new_lines.append(f'{indent}    {error_code});')
            else:
                new_lines.append(line)
        else:
            new_lines.append(line)
    
    new_content = '\n'.join(new_lines)
    
    with open(filename, 'w') as f:
        f.write(new_content)
    
    print(f'Refactored {filename}')
    print(f'Changed {len([l for l in lines if "char *configPath" in l])} configPath declarations')
    print(f'Split {len([l for l in lines if "TestFailureHelper(" in l and len(l) > 120])} long lines')

if __name__ == '__main__':
    refactor_file(sys.argv[1])
