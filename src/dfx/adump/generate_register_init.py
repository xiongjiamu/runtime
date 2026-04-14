#!/usr/bin/env python3
"""
Register Initialization Code Generator for CloudV4 Platform

This script processes reginfo*.txt files and generates C++ initialization code
for CloudV4Register() function. It handles both normal and debug registers
from AIC (AI Core) and AIV (AI Vector Core) register files.

Usage:
    python generate_register_init.py

The script will:
1. Find all reginfo*.txt files in the script directory
2. Parse register information from each file
3. Merge consecutive addresses for optimization
4. Generate C++ CloudV4Register() initialization function
5. Validate the generated output
"""

import os
import re
from collections import defaultdict

# Disable proxy to avoid authentication errors
os.environ.pop('http_proxy', None)
os.environ.pop('https_proxy', None)
os.environ.pop('HTTP_PROXY', None)
os.environ.pop('HTTPS_PROXY', None)


def parse_bit_width(bit_width_str):
    """
    Parse bit width string like '31:0' to get width in bits.
    
    Args:
        bit_width_str: String in format 'high:low' (e.g., '31:0')
    
    Returns:
        int: Bit width (high - low + 1), default 32 if parsing fails
    
    Example:
        parse_bit_width('31:0') -> 32
        parse_bit_width('15:0') -> 16
    """
    match = re.match(r'(\d+):(\d+)', bit_width_str)
    if match:
        high = int(match.group(1))
        low = int(match.group(2))
        return high - low + 1
    return 32  # default to 32 bits


def get_register_type(file_type='AIC'):
    """
    Determine register type from file type.
    
    Args:
        file_type: String indicating file type ('AIC' or 'AIV')
    
    Returns:
        str: Register type string in C++ format
    
    Note:
        Register type is determined solely by the filename (AIC or AIV),
        not by the content of the file.
    
    Example:
        get_register_type('AIC') -> 'RegisterType::AIC'
        get_register_type('AIV') -> 'RegisterType::AIV'
    """
    # Always use file type as register type
    return f'RegisterType::{file_type}'


def merge_consecutive_addresses(registers, address_gap):
    """
    Merge registers with consecutive addresses and same type.
    
    This function optimizes register representation by merging consecutive
    registers into ranges, reducing the number of entries in the
    initialization code.
    
    Args:
        registers: List of register dictionaries with 'address', 'bit_width', 'type'
        address_gap: Gap between consecutive register addresses (4 for normal, 1 for debug)
    
    Returns:
        dict: Dictionary mapping register types to merged register ranges
              Each range has 'start', 'count', 'bit_width' keys
    
    Example:
        Input:  [{'address': 0x100, 'bit_width': 32, 'type': 'AIC'},
                  {'address': 0x104, 'bit_width': 32, 'type': 'AIC'},
                  {'address': 0x108, 'bit_width': 32, 'type': 'AIC'}]
        Output: {'AIC': [{'start': 0x100, 'count': 3, 'bit_width': 32}]}
    """
    if not registers:
        return {}
    
    # Sort by address
    sorted_regs = sorted(registers, key=lambda x: x['address'])
    
    # Group by type
    by_type = defaultdict(list)
    for reg in sorted_regs:
        by_type[reg['type']].append(reg)
    
    # Merge within each type
    merged_by_type = {}
    for reg_type, regs in by_type.items():
        if not regs:
            continue
        
        merged = []
        current_start = regs[0]['address']
        current_count = 1
        current_bit_width = regs[0]['bit_width']
        
        # Iterate through registers and merge consecutive ones
        for reg in regs[1:]:
            # Check if this register is consecutive and has same bit width
            if reg['address'] == current_start + current_count * address_gap and reg['bit_width'] == current_bit_width:
                current_count += 1
            else:
                # End of consecutive sequence, save current range
                merged.append({
                    'start': current_start,
                    'count': current_count,
                    'bit_width': current_bit_width
                })
                current_start = reg['address']
                current_count = 1
                current_bit_width = reg['bit_width']
        
        # Don't forget the last range
        merged.append({
            'start': current_start,
            'count': current_count,
            'bit_width': current_bit_width
        })
        
        merged_by_type[reg_type] = merged
    
    return merged_by_type


def backup_duplicate_file(duplicate_file):
    """
    Backup the old duplicate address file by renaming to .bak.
    
    Args:
        duplicate_file: Path to the duplicate address file
    """
    if os.path.exists(duplicate_file):
        backup_file = duplicate_file + '.bak'
        try:
            if os.path.exists(backup_file):
                os.remove(backup_file)
            os.rename(duplicate_file, backup_file)
            print(f"Backed up old duplicate file to {backup_file}")
        except Exception as e:
            print(f"Warning: Failed to backup duplicate file: {e}")


def write_duplicate_addresses(duplicate_file, duplicate_info):
    """
    Write duplicate address information to a text file.
    
    Args:
        duplicate_file: Path to the duplicate address file
        duplicate_info: Dictionary with duplicate address information
                      - 'normal': List of duplicate normal register info
                      - 'debug': List of duplicate debug register info
    """
    if not duplicate_info['normal'] and not duplicate_info['debug']:
        # No duplicates, remove old file if exists
        if os.path.exists(duplicate_file):
            try:
                os.remove(duplicate_file)
                print(f"No duplicates found, removed old duplicate file")
            except Exception as e:
                print(f"Warning: Failed to remove duplicate file: {e}")
        return
    
    try:
        with open(duplicate_file, 'w') as f:
            f.write("# Duplicate Register Addresses Report\n")
            f.write("# Generated by generate_register_init.py\n")
            f.write(f"# Total duplicate normal registers: {len(duplicate_info['normal'])}\n")
            f.write(f"# Total duplicate debug registers: {len(duplicate_info['debug'])}\n")
            f.write("#\n\n")
            
            if duplicate_info['normal']:
                f.write("=== Duplicate Normal Registers ===\n")
                f.write("# Format: Address (hex) | Register Name | Line Number\n")
                for dup in duplicate_info['normal']:
                    f.write(f"0x{dup['address']:x} | {dup['name']:30s} | Line {dup['line']}\n")
                f.write("\n")
            
            if duplicate_info['debug']:
                f.write("=== Duplicate Debug Registers ===\n")
                f.write("# Format: Address (hex) | Line Number\n")
                for dup in duplicate_info['debug']:
                    f.write(f"0x{dup['address']:x} | Line {dup['line']}\n")
                f.write("\n")
            
            f.write("# End of report\n")
        
        print(f"Written duplicate addresses to {duplicate_file}")
        print(f"  - Normal duplicates: {len(duplicate_info['normal'])}")
        print(f"  - Debug duplicates: {len(duplicate_info['debug'])}")
    except Exception as e:
        print(f"Error writing duplicate file: {e}")


def process_reginfo(input_file, file_type='AIC'):
    """
    Process reginfo.txt file and extract register information.
    
    This function parses the reginfo file format and extracts both
    normal registers and debug registers. The file type (AIC or AIV)
    is determined from the filename and used to classify all registers.
    
    Args:
        input_file: Path to the reginfo file
        file_type: String indicating file type ('AIC' or 'AIV')
    
    Returns:
        tuple: (normal_registers, debug_registers, duplicate_info)
                - normal_registers: List of normal register dictionaries
                - debug_registers: List of debug register dictionaries
                - duplicate_info: Dictionary with duplicate information
                  * 'normal': List of duplicate normal register info
                  * 'debug': List of duplicate debug register info
                  * 'file': Name of the input file
    
    File Format:
        Each line contains: operation reg_name reg_addr bit_width value
        Example: 'read SC_GPR0 0x100 31:0 AIC'
    
    Special Cases:
        - Skipped operations: 'judge', 'end', 'lookup'
        - Skipped registers: 'SC_SYSCTRL_LOCK', 'SYSCTRL_LOCK'
        - Debug registers: Detected by 'SC_DBG_DBG_ADDR_L' and 'SC_DBG_ADDR_H' pattern
        - Duplicate addresses: First occurrence is kept, duplicates are recorded
    """
    normal_registers = []
    debug_registers = []
    
    # Track seen addresses to remove duplicates
    seen_normal_addresses = set()
    seen_debug_addresses = set()
    
    # Track duplicate addresses for reporting
    duplicate_info = {
        'normal': [],
        'debug': [],
        'file': os.path.basename(input_file)
    }
    
    try:
        with open(input_file, 'r') as f:
            lines = f.readlines()
    except FileNotFoundError:
        print(f"Error: File not found: {input_file}")
        return [], []
    except Exception as e:
        print(f"Error opening file {input_file}: {e}")
        return [], []
    
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        
        # Skip empty lines and comments
        if not line or line.startswith('#'):
            i += 1
            continue
        
        # Parse line: operation reg_name reg_addr bit_width value
        parts = line.split()
        if len(parts) < 5:
            i += 1
            continue
        
        operation = parts[0]
        reg_name = parts[1]
        reg_addr = parts[2]
        bit_width = parts[3]
        value = parts[4]
        
        # Skip based on operation type
        if operation in ['judge', 'end', 'lookup']:
            i += 1
            continue
        
        # Skip specific register names that should not be dumped
        if reg_name in ['SC_SYSCTRL_LOCK', 'SYSCTRL_LOCK']:
            i += 1
            continue
        
        # Check for Debug register block (SC_DBG_ADDR_L followed by SC_DBG_ADDR_H)
        if reg_name == 'SC_DBG_ADDR_L' and i + 1 < len(lines):
            next_line = lines[i + 1].strip()
            next_parts = next_line.split()
            if len(next_parts) >= 2 and next_parts[1] == 'SC_DBG_ADDR_H':
                # This is a Debug register block
                try:
                    low_value = int(value, 16)
                    high_value = int(next_parts[4], 16)
                except ValueError as e:
                    print(f"Error parsing hex values at line {i}: {e}")
                    i += 1
                    continue
                
                # Concatenate high and low to form 64-bit address
                debug_addr = (high_value << 32) | low_value
                
                # Check for duplicate debug address
                if debug_addr in seen_debug_addresses:
                    print(f"Warning: Duplicate debug address 0x{debug_addr:x} skipped (line {i+1})")
                    # Record duplicate information
                    duplicate_info['debug'].append({
                        'address': debug_addr,
                        'line': i + 1
                    })
                    i += 1  # Skip to next line (SC_DBG_ADDR_H)
                    continue
                
                # Mark this address as seen
                seen_debug_addresses.add(debug_addr)
                
                # Debug register type is determined by file type (AIC or AIV)
                # NOT by the content of the file
                debug_type = f'RegisterType::{file_type}_DBG'
                
                debug_registers.append({
                    'name': 'Debug',
                    'address': debug_addr,
                    'bit_width': parse_bit_width(bit_width),
                    'type': debug_type
                })
                i += 1  # Skip the next line (SC_DBG_ADDR_H)
                continue
        
        # Skip other debug-related lines (SC_DBG_DATA_0, etc.)
        if 'SC_DBG' in reg_name:
            i += 1
            continue
        
        # Parse normal register address
        try:
            normal_addr = int(reg_addr, 16)
        except ValueError as e:
            print(f"Error parsing register address at line {i}: {e}")
            i += 1
            continue
        
        # Check for duplicate normal address
        if normal_addr in seen_normal_addresses:
            print(f"Warning: Duplicate normal address 0x{normal_addr:x} ({reg_name}) skipped (line {i+1})")
            # Record duplicate information
            duplicate_info['normal'].append({
                'address': normal_addr,
                'name': reg_name,
                'line': i + 1
            })
            i += 1
            continue
        
        # Mark this address as seen
        seen_normal_addresses.add(normal_addr)
        
        # Normal register - type determined by file type
        normal_registers.append({
            'name': reg_name,
            'address': normal_addr,
            'bit_width': parse_bit_width(bit_width),
            'type': get_register_type(file_type)
        })
        i += 1
    
    return normal_registers, debug_registers, duplicate_info


def generate_cpp_output(all_normal_registers, all_debug_registers, output_file):
    """
    Generate C++ CloudV4Register() initialization function.
    
    This function merges all registers from multiple files and generates
    a complete C++ initialization function for the register table map.
    
    Args:
        all_normal_registers: List of normal register lists from all files
        all_debug_registers: List of debug register lists from all files
        output_file: Path to the output C++ file
    
    Output Format:
        Generates a C++ function that initializes registerTableMap_ with
        register type mappings to address ranges.
    
    Example Output:
        void CloudV4Register() {
            registerTableMap_ = {
                {RegisterType::AIC, {
                    {0x100, 32, 4},
                    {0x200, 8, 1},
                }},
                {RegisterType::AIC_DBG, {
                    {0x1000, 32, 1},
                }},
            };
        }
    """
    # Merge all normal registers from all files
    merged_all_normal = {}
    for normal_registers in all_normal_registers:
        merged = merge_consecutive_addresses(normal_registers, 4)
        for reg_type, ranges in merged.items():
            if reg_type not in merged_all_normal:
                merged_all_normal[reg_type] = []
            merged_all_normal[reg_type].extend(ranges)
    
    # Merge all debug registers from all files
    merged_all_debug = {}
    for debug_registers in all_debug_registers:
        merged = merge_consecutive_addresses(debug_registers, 1)
        for reg_type, ranges in merged.items():
            if reg_type not in merged_all_debug:
                merged_all_debug[reg_type] = []
            merged_all_debug[reg_type].extend(ranges)
    
    # Count total registers for statistics
    total_normal = sum(len(regs) for regs in all_normal_registers)
    total_debug = sum(len(regs) for regs in all_debug_registers)
    
    # Generate C++ code header
    cpp_code = f"""// Auto-generated CloudV4Register initialization function
// Normal registers: {total_normal} registers
// Debug registers: {total_debug} registers

void CloudV4Register() {{
    registerTableMap_ = {{
"""
    
    # Add normal register types first
    for reg_type in sorted(merged_all_normal.keys()):
        ranges = merged_all_normal[reg_type]
        ranges = sorted(ranges, key=lambda x: x['start'])
        
        if ranges:
            cpp_code += f"        {{{reg_type}, {{\n"
            for reg_range in ranges:
                cpp_code += f"            {{0x{reg_range['start']:x}, {reg_range['bit_width']}, {reg_range['count']} }},\n"
            cpp_code += "        }},\n"
    
    # Add debug register types after normal registers
    for reg_type in sorted(merged_all_debug.keys()):
        ranges = merged_all_debug[reg_type]
        ranges = sorted(ranges, key=lambda x: x['start'])
        
        if ranges:
            cpp_code += f"        {{{reg_type}, {{\n"
            for reg_range in ranges:
                cpp_code += f"            {{0x{reg_range['start']:x}, {reg_range['bit_width']}, {reg_range['count']} }},\n"
            cpp_code += "        }},\n"
    
    # Generate C++ code footer
    cpp_code += """    };
}
"""
    
    # Write to output file
    with open(output_file, 'w') as f:
        f.write(cpp_code)
    
    print(f"Generated {output_file}")
    print(f"Total normal registers: {total_normal}")
    print(f"Total debug registers: {total_debug}")


def parse_output_ranges(output_file):
    """
    Parse address ranges from generated output file.
    
    This function reads the generated C++ file and extracts all
    register address ranges for validation purposes.
    
    Args:
        output_file: Path to the generated C++ file
    
    Returns:
        list: List of range dictionaries with 'start', 'end', 'gap', 'count', 'type'
    
    Each range represents a block of consecutive registers that can be
    read in a single operation.
    """
    try:
        with open(output_file, 'r') as f:
            content = f.read()
    except Exception as e:
        print(f"[X] Error reading output file: {e}")
        return []
    
    # Find all RegisterType:: patterns and their positions
    reg_type_pattern = r'RegisterType::(\w+)'
    reg_types = list(re.finditer(reg_type_pattern, content))
    
    ranges = []
    
    # For each RegisterType, find following address ranges
    for i, match in enumerate(reg_types):
        reg_type = match.group(1)
        start_pos = match.end()
        
        # Find next RegisterType or end of content
        if i + 1 < len(reg_types):
            end_pos = reg_types[i + 1].start()
        else:
            end_pos = len(content)
        
        section = content[start_pos:end_pos]
        
        # Find all address ranges in this section
        addr_pattern = r'\{(0x[0-9a-fA-F]+),\s*(\d+),\s*(\d+)\s*\}'
        addr_matches = re.findall(addr_pattern, section)
        
        for addr_str, bit_width, count in addr_matches:
            start_addr = int(addr_str, 16)
            count_int = int(count)
            bit_width_int = int(bit_width)
            
            # Determine if this is a debug register by checking type name
            is_debug = '_DBG' in reg_type
            
            # Determine address gap based on register type and bit width
            if is_debug:
                gap = 1  # Debug registers have gap of 1
            else:
                if bit_width_int == 64:
                    gap = 8
                elif bit_width_int == 32:
                    gap = 4
                else:
                    gap = 4  # default
            
            end_addr = start_addr + (count_int - 1) * gap
            ranges.append({
                'start': start_addr,
                'end': end_addr,
                'gap': gap,
                'count': count_int,
                'type': reg_type
            })
    
    return ranges


def is_address_in_ranges(address, ranges, gap=4):
    """
    Check if address is in any of the given ranges.
    
    This function validates that a register address falls within
    one of the generated address ranges and aligns properly.
    
    Args:
        address: Register address to check
        ranges: List of range dictionaries from parse_output_ranges
        gap: Expected address gap (4 for normal, 1 for debug)
    
    Returns:
        bool: True if address is in ranges and aligns correctly
    """
    for r in ranges:
        if r['gap'] == gap:
            if address >= r['start'] and address <= r['end']:
                # Check if address aligns with gap
                if (address - r['start']) % gap == 0:
                    return True
    return False


def validate_registers(all_normal_registers, all_debug_registers, output_file):
    """
    Validate that all register addresses are in output ranges.
    
    This function ensures that every register from the input files
    is properly represented in the generated output.
    
    Args:
        all_normal_registers: List of normal register lists from all files
        all_debug_registers: List of debug register lists from all files
        output_file: Path to the generated C++ file
    
    Returns:
        bool: True if all addresses are valid, False otherwise
    
    Validation Steps:
        1. Parse output ranges from generated file
        2. Check all normal register addresses (gap=4)
        3. Check all debug register addresses (gap=1)
        4. Report any missing or misaligned addresses
    """
    print(f"\n=== Validating register addresses ===")
    
    # Parse output ranges
    ranges = parse_output_ranges(output_file)
    
    if not ranges:
        print(f"[X] Error: No address ranges found in output file")
        return False
    
    print(f"[OK] Found {len(ranges)} address ranges in output")
    
    # Validate normal registers
    normal_errors = []
    for normal_registers in all_normal_registers:
        for reg in normal_registers:
            addr = reg['address']
            if not is_address_in_ranges(addr, ranges, gap=4):
                normal_errors.append(f"0x{addr:x} ({reg['name']})")
    
    if normal_errors:
        print(f"[X] Error: {len(normal_errors)} normal register addresses not in ranges:")
        for error in normal_errors[:10]:  # Show first 10 errors
            print(f"    - {error}")
        if len(normal_errors) > 10:
            print(f"    ... and {len(normal_errors) - 10} more")
        return False
    else:
        total_normal = sum(len(regs) for regs in all_normal_registers)
        print(f"[OK] All {total_normal} normal register addresses are in ranges")
    
    # Validate debug registers
    debug_errors = []
    for debug_registers in all_debug_registers:
        for reg in debug_registers:
            addr = reg['address']
            if not is_address_in_ranges(addr, ranges, gap=1):
                debug_errors.append(f"0x{addr:x} ({reg['name']})")
    
    if debug_errors:
        print(f"[X] Error: {len(debug_errors)} debug register addresses not in ranges:")
        for error in debug_errors[:10]:  # Show first 10 errors
            print(f"    - {error}")
        if len(debug_errors) > 10:
            print(f"    ... and {len(debug_errors) - 10} more")
        return False
    else:
        total_debug = sum(len(regs) for regs in all_debug_registers)
        print(f"[OK] All {total_debug} debug register addresses are in ranges")
    
    print(f"[OK] All register addresses validated!")
    return True


def validate_output(output_file, expected_normal, expected_debug):
    """
    Validate the generated output file structure and content.
    
    This function performs comprehensive validation of the generated
    C++ file to ensure it meets all requirements.
    
    Args:
        output_file: Path to the generated C++ file
        expected_normal: Expected number of normal registers
        expected_debug: Expected number of debug registers
    
    Returns:
        bool: True if validation passes, False otherwise
    
    Validation Checks:
        1. File exists and is readable
        2. CloudV4Register() function exists
        3. registerTableMap_ variable exists
        4. Register count comments match expected values
        5. Brackets are balanced
        6. RegisterType patterns are present
        7. Hex addresses are present
    """
    print(f"\n=== Validating output file: {output_file} ===")
    
    try:
        with open(output_file, 'r') as f:
            content = f.read()
    except FileNotFoundError:
        print(f"[X] Error: Output file not found: {output_file}")
        return False
    except Exception as e:
        print(f"[X] Error reading output file: {e}")
        return False
    
    # Check if CloudV4Register function exists
    if 'void CloudV4Register()' not in content:
        print(f"[X] Error: CloudV4Register() function not found in output")
        return False
    print(f"[OK] CloudV4Register() function found")
    
    # Check if registerTableMap_ exists
    if 'registerTableMap_' not in content:
        print(f"[X] Error: registerTableMap_ not found in output")
        return False
    print(f"[OK] registerTableMap_ found")
    
    # Check register count comments
    if f'Normal registers: {expected_normal} registers' not in content:
        print(f"[X] Error: Normal register count mismatch. Expected {expected_normal}")
        return False
    print(f"[OK] Normal register count correct: {expected_normal}")
    
    if f'Debug registers: {expected_debug} registers' not in content:
        print(f"[X] Error: Debug register count mismatch. Expected {expected_debug}")
        return False
    print(f"[OK] Debug register count correct: {expected_debug}")
    
    # Check bracket balance
    open_braces = content.count('{')
    close_braces = content.count('}')
    if open_braces != close_braces:
        print(f"[X] Error: Bracket mismatch. {{: {open_braces}, }}: {close_braces}")
        return False
    print(f"[OK] Brackets balanced: {open_braces} pairs")
    
    # Check for RegisterType patterns
    import re
    register_types = re.findall(r'RegisterType::(\w+)', content)
    if not register_types:
        print(f"[X] Error: No RegisterType found in output")
        return False
    print(f"[OK] Found {len(set(register_types))} unique register types: {', '.join(sorted(set(register_types)))}")
    
    # Check for address patterns
    addresses = re.findall(r'0x[0-9a-fA-F]+', content)
    if not addresses:
        print(f"[X] Error: No hex addresses found in output")
        return False
    print(f"[OK] Found {len(addresses)} hex addresses")
    
    print(f"[OK] Output file validation passed!")
    return True


def main():
    """
    Main function to orchestrate the register code generation process.
    
    This function:
        1. Locates all reginfo*.txt files in the script directory
        2. Processes each file to extract register information
        3. Generates the C++ CloudV4Register() initialization function
        4. Validates the generated output
        5. Validates that all register addresses are covered
        6. Writes duplicate addresses to a separate file
    
    The script directory is determined automatically from __file__.
    Output is written to 'output.cpp' in the same directory.
    Duplicate addresses are written to 'duplicate_addresses.txt' in the same directory.
    """
    import glob
    import os
    
    # Get script directory (where this Python file is located)
    script_dir = os.path.dirname(os.path.abspath(__file__))
    output_file = os.path.join(script_dir, 'output.cpp')
    duplicate_file = os.path.join(script_dir, 'duplicate_addresses.txt')
    
    # Backup old duplicate file before generating new one
    backup_duplicate_file(duplicate_file)
    
    # Find all reginfo*.txt files in the script directory
    pattern = os.path.join(script_dir, 'reginfo*.txt')
    files = glob.glob(pattern)
    
    if not files:
        print(f"No reginfo*.txt files found in {script_dir}")
        return
    
    all_normal_registers = []
    all_debug_registers = []
    all_duplicate_info = []
    
    # Process each reginfo file
    for input_file in files:
        # Determine file type from filename (AIC or AIV)
        filename = os.path.basename(input_file)
        if 'AIV' in filename:
            file_type = 'AIV'
        elif 'AIC' in filename:
            file_type = 'AIC'
        else:
            file_type = 'AIC'  # default
        
        try:
            print(f"Processing {input_file} (type: {file_type})")
            normal_registers, debug_registers, duplicate_info = process_reginfo(input_file, file_type)
            all_normal_registers.append(normal_registers)
            all_debug_registers.append(debug_registers)
            all_duplicate_info.append(duplicate_info)
        except Exception as e:
            print(f"Error processing {input_file}: {e}")
    
    # Generate a single output file with all registers
    generate_cpp_output(all_normal_registers, all_debug_registers, output_file)
    
    # Validate the output file structure
    total_normal = sum(len(regs) for regs in all_normal_registers)
    total_debug = sum(len(regs) for regs in all_debug_registers)
    validate_output(output_file, total_normal, total_debug)
    
    # Validate that all register addresses are in the output ranges
    validate_registers(all_normal_registers, all_debug_registers, output_file)
    
    # Write duplicate addresses to file
    combined_duplicate_info = {
        'normal': [],
        'debug': [],
        'files': [dup['file'] for dup in all_duplicate_info]
    }
    
    # Combine all duplicate information
    for dup_info in all_duplicate_info:
        combined_duplicate_info['normal'].extend(dup_info['normal'])
        combined_duplicate_info['debug'].extend(dup_info['debug'])
    
    # Write combined duplicate information to file
    write_duplicate_addresses(duplicate_file, combined_duplicate_info)


if __name__ == '__main__':
    main()
