#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
import os
import re
import sys
import logging
from enum import Enum

ACL_RT_SET = {"acl_rt_impl.h"}
ACL_MODEL_SET = set()
ACL_OP_EXECUTOR_SET = set()


def get_func_infos(func):
    pattern = (r'((?:(?:const|volatile|static)\s+)*\w+(?:\s*\*+\s*)?)'
               r'\s*(\w+)\s*\('
               r'(\s*(?:(?:(?:(?:const|volatile|static)\s+)*\w+(?:\s*(?:\*+\s*)+)?)\s*\w+\s*'
               r'(?:\[[^\]]*?\])*(?:,[\s\.]*)?)*)\)')
    match = re.search(pattern, func)
    if match:
        return_type = match.group(1)
        func_name = match.group(2)
        params = match.group(3)

        if params == "void":
            param_names = []
        else:
            param_pattern = r'\b(\w+)\s*(?:\[[^\]]*?\])*(?:,|$)'
            param_names = re.findall(param_pattern, params)
        return return_type, func_name, param_names
    else:
        logging.warning("No match func: %s", func)
        return None, None, None

PATTERN_FUNCTION = re.compile(r'ACL_FUNC_VISIBILITY\s+\n*(.+\w+\([^();]*\);)')

PATTERN_RETURN = re.compile(r'([^ ]+[ *])\w+\([^;]+;')

RETURN_STATEMENTS = {
    'aclDataType': '    return ACL_DT_UNDEFINED;',
    'aclFormat': '    return ACL_FORMAT_UNDEFINED;',
    'aclError': '    printf("[ERROR]: stub library cannot be used for execution, please check your \
environment variables and compilation options to make sure you use the correct ACL library.\\n");\n    \
return static_cast<aclError>(ACL_ERROR_COMPILING_STUB_MODE);',
    'void': '',
    'size_t': '    return static_cast<size_t>(0);',
    'uint8_t': '    return static_cast<uint8_t>(0);',
    'int32_t': '    return static_cast<int32_t>(0);',
    'uint32_t': '    return static_cast<uint32_t>(0);',
    'int64_t': '    return static_cast<int64_t>(0);',
    'uint64_t': '    return static_cast<uint64_t>(0);',
    'aclFloat16': '    return static_cast<aclFloat16>(0);',
    'float': '    return 0.0f;',
    'bool': '    return false;',
    'double': '    return static_cast<double>(0.0f);',
    'acltdtTensorType': '    return ACL_TENSOR_DATA_TENSOR;',
    'aclrtBinary': '    return nullptr;',
    'aclrtAllocatorDesc': '    return nullptr;'
}

HANDLE_GET = '\n'                       \
             'std::string GetSoPath(const void *instance, std::string so_name)\n'    \
             '{\n'   \
             '   Dl_info dlInfo;\n' \
             '   std::string realFilePath;\n'   \
             '   if (dladdr(instance, &dlInfo) == 0) {\n'   \
             '       printf("Call dladdr failed.\\n");\n'    \
             '       return realFilePath;\n'    \
             '   }\n'   \
             '   std::string soPath = dlInfo.dli_fname;\n'  \
             '   if (soPath.empty()) {\n'   \
             '       printf("So file path is empty.\\n");\n' \
             '       return realFilePath;\n'    \
             '   }\n'   \
             '   char resolvedPath[PATH_MAX] = {0x00};\n'   \
             '   if (realpath(soPath.c_str(), resolvedPath) == NULL) {\n'   \
             '       printf("Got realpath failed, soPath is %s.\\n", soPath.c_str());\n' \
             '       return realFilePath;\n'    \
             '    }\n'   \
             '    std::string soFilePath = resolvedPath;\n'  \
             '    std::string::size_type pos = soFilePath.rfind(\'/\');\n' \
             '    if (pos == std::string::npos) {\n' \
             '        printf("Invalid path %s, not contain /\\n", soFilePath.c_str());\n' \
             '        return realFilePath;\n'    \
             '    }\n'   \
             '    realFilePath = soFilePath.substr(0, pos + 1);\n'   \
             '    return realFilePath + so_name;\n'  \
             '}\n'   \
             '\n'   \
             '\n'   \
             'void *GetSoHandleAclRt() {\n' \
             '  static void *dl_handle = dlopen("libruntime.so", RTLD_NOW | RTLD_GLOBAL);\n'  \
             '  if (!dl_handle) {\n'    \
             '      printf("Falied to dlopen libruntime.so, please check your install environment.\\n");\n'    \
             '      _exit(-1);\n'   \
             '  }\n'    \
             '  return dl_handle;\n'    \
             '}\n'  \
             '\n'   \
             '\n'   \
             'void *GetSoHandleAclModel() {\n' \
             '  static void *dl_handle = dlopen(GetSoPath((void *)GetSoHandleAclModel, \
"libacl_mdl.so").c_str(), RTLD_NOW | RTLD_GLOBAL);\n'  \
             '  if (!dl_handle) {\n'    \
             '      printf("Falied to dlopen libacl_mdl.so, please check your install environment.\\n");\n'    \
             '      _exit(-1);\n'   \
             '  }\n'    \
             '  return dl_handle;\n'    \
             '}\n'  \
             '\n'   \
             '\n'   \
             'void *GetSoHandleAclOpExecutor() {\n' \
             '  static void *dl_handle = dlopen(GetSoPath((void *)GetSoHandleAclOpExecutor, \
"libacl_op_executor.so").c_str(), RTLD_NOW | RTLD_GLOBAL);\n'  \
             '  if (!dl_handle) {\n'    \
             '      printf("Falied to dlopen libacl_op_executor.so, please check your install environment.\\n");\n'    \
             '      _exit(-1);\n'   \
             '  }\n'    \
             '  return dl_handle;\n'    \
             '}\n'  \
             '\n'   \
             '#define ASSERT_SOHANDLE_VALID(handle)\\\n'    \
             'if (!handle) {\\\n'   \
             '  printf("handle for \'%s\' is null.\\n", __FUNCTION__);\\\n' \
             '  _exit(-1);\\\n' \
             '}\n'


class PathType(Enum):
    RUNTIME_INC = 1
    GE_INC = 2


def collect_header_files(path, path_type):
    """input path,return relevant header files"""
    acl_headers = []
    for root, _, files in os.walk(path):
        files.sort()
        for file in files:
            file_name = file.split("/")[-1]
            if path_type == PathType.RUNTIME_INC and file_name in ACL_RT_SET:
                file_path = os.path.join(root, file)
                file_path = file_path.replace('\\', '/')
                acl_headers.append(file_path)
            elif path_type == PathType.GE_INC and (file_name in ACL_MODEL_SET or file_name in ACL_OP_EXECUTOR_SET):
                file_path = os.path.join(root, file)
                file_path = file_path.replace('\\', '/')
                acl_headers.append(file_path)
    return acl_headers


def collect_functions(file_path):
    signatures = []
    with open(file_path, encoding='utf-8') as f:
        content = f.read()
        matches = PATTERN_FUNCTION.findall(content)
        for signature in matches:
            signatures.append(signature)
            return_type, func_name, param_names = get_func_infos(signature)
    return signatures
    

def process_headers(headers, inc_dir, content):
    total = 0
    for header in headers:
        if not header.endswith('.h'):
            continue
        file_name = os.path.basename(header)
        so_handler = "GetSoHandleAclRt"
        if file_name in ACL_RT_SET:
            so_handler = "GetSoHandleAclRt"
        if file_name in ACL_OP_EXECUTOR_SET:
            so_handler = "GetSoHandleAclOpExecutor"
        if file_name in ACL_MODEL_SET:
            so_handler = "GetSoHandleAclModel"
        content.append("// stub for {}\n".format(header[len(inc_dir):]))
        functions = collect_functions(header)
        logging.info("inc file:%s, functions numbers:%s", header, len(functions))
        total += len(functions)
        for func in functions:
            content.append("{}\n".format(implement_function(func, so_handler)))
            content.append("\n")
    return total


def implement_function(func, so_handler):
    pattern = r'^(.*)\b(\w+)\('
    func_ptr = re.sub(pattern, r'\1(*)(', func)
    func_ptr = re.sub(r'\s\s+', r' ', func_ptr)
    func_ptr = func_ptr[:len(func_ptr) - 1]
    
    func_prototype = re.sub(pattern, r'\1(*temp_func_ptr)(', func)
    func_prototype = re.sub(r'\s\s+', r' ', func_prototype)
    func_prototype = func_prototype[:len(func_prototype) - 1]
    
    return_type, func_name, param_names = get_func_infos(func)

    function_def = ""
    if func_name == "aclAppLog":
        logging.info(func_name)
    else:
        function_def += func[:len(func) - 1]
        function_def += '\n'
        function_def += '{\n'
        function_def += '   static ' + func_prototype + ' ='
        function_def += '\n'
        function_def += '       (' + func_ptr + ')dlsym(' + so_handler + '(), "' + func_name + '");\n'
        function_def += '   ASSERT_SOHANDLE_VALID(temp_func_ptr);\n'
        function_def += '   return temp_func_ptr'
        function_def += '('
        function_def += ", ".join(param_names)
        function_def += ');'
        function_def += '\n'
        function_def += '}'
    return function_def


def generate_stub_file(ge_inc_dir, runtime_inc_dir):
    """input inc_dir and return relevant contents"""
    ge_header_files = collect_header_files(ge_inc_dir, PathType.GE_INC)
    runtime_header_files = collect_header_files(runtime_inc_dir, PathType.RUNTIME_INC)
    logging.info("header files has been generated")
    acl_content = generate_function(ge_header_files, runtime_header_files, ge_inc_dir, runtime_inc_dir)
    acl_content.append("extern \"C\" void aclAppLogWithArgs(aclLogLevel logLevel, const char *func,")
    acl_content.append(" const char *file, uint32_t line, const char *fmt, va_list args);\n\n")
    acl_content.append("void aclAppLog(aclLogLevel logLevel, const char *func, const char *file,")
    acl_content.append(" uint32_t line, const char *fmt, ...) {\n")
    acl_content.append("    va_list args;\n")
    acl_content.append("    va_start(args, fmt);\n")
    acl_content.append("    static void (*temp_func_ptr)(aclLogLevel logLevel, const char *func,")
    acl_content.append(" const char *file, uint32_t line, const char *fmt, va_list args) =\n")
    acl_content.append("        (void (*)(aclLogLevel logLevel, const char *func, const char *file,")
    acl_content.append(" uint32_t line, const char *fmt, va_list args))dlsym(GetSoHandleAclRt(),")
    acl_content.append(" \"aclAppLogWithArgs\");\n")
    acl_content.append("    temp_func_ptr(logLevel, func, file, line, fmt, args);\n")
    acl_content.append("    va_end(args);\n")
    acl_content.append("}\n\n")
    acl_content.append("extern \"C\" {\n")
    acl_content.append("ACL_FUNC_VISIBILITY aclError aclrtSetDeviceWithoutTsdVXX(int32_t deviceID);\n")
    acl_content.append("ACL_FUNC_VISIBILITY aclError aclrtResetDeviceWithoutTsdVXX(int32_t deviceID);\n")
    acl_content.append("}\n")
    acl_content.append("ACL_FUNC_VISIBILITY aclError aclrtSetDeviceWithoutTsdVXX(int32_t deviceId\n)" +
    "{\n    return ACL_ERROR_COMPILING_STUB_MODE;\n}\n\n")
    acl_content.append("ACL_FUNC_VISIBILITY aclError aclrtReSetDeviceWithoutTsdVXX(int32_t deviceId\n)" +
    "{\n    return ACL_ERROR_COMPILING_STUB_MODE;\n}\n\n")
    logging.info("acl_content has been generated")
    return acl_content


def generate_function(ge_header_files, runtime_header_files, ge_inc_dir, runtime_inc_dir):
    includes = []
    includes.append('#include <stdio.h>\n')
    includes.append('#include <dlfcn.h>\n')
    includes.append('#include <unistd.h>\n')
    includes.append('#include <limits.h>\n')
    includes.append('#include <string>\n')
    includes.append('#include <cstdarg>\n')
    # generate includes
    for header in ge_header_files:
        if not header.endswith('.h'):
            continue
        include_str = '#include "acl/{}"\n'.format(header[len(ge_inc_dir):])
        includes.append(include_str)
    for header in runtime_header_files:
        if not header.endswith('.h'):
            continue
        include_str = '#include "{}"\n'.format(header[len(runtime_inc_dir):])
        includes.append(include_str)

    content = includes
    content.append('// LCOV_EXCL_START\n')
    content.append(HANDLE_GET)
    logging.info("include concent build success")
    total = 0
    content.append('\n')
    # generate implement
    total += process_headers(ge_header_files, ge_inc_dir, content)
    total += process_headers(runtime_header_files, runtime_inc_dir, content)
    logging.info("implement concent build success")
    logging.info('total functions number is %s', total)
    content.append('// LCOV_EXCL_STOP\n')
    return content


def gen_code(ge_inc_dir, runtime_inc_dir, stub_path):
    """input inc_dir and relevant cpp files"""
    if not ge_inc_dir.endswith('/'):
        ge_inc_dir += '/'
    if not runtime_inc_dir.endswith('/'):
        runtime_inc_dir += '/'
    acl_content = generate_stub_file(ge_inc_dir, runtime_inc_dir)
    with open(stub_path, mode='w', encoding='utf-8') as f:
        f.writelines(acl_content)

if __name__ == '__main__':
    ge_include_dir = sys.argv[1]
    runtime_include_dir = sys.argv[2]
    stub_file = sys.argv[3]
    ge_inc_dir = os.path.abspath(ge_include_dir)
    runtime_inc_dir = os.path.abspath(runtime_include_dir)
    logging.basicConfig(stream=sys.stdout, level=logging.INFO, format='[%(levelname)s] %(message)s')
    gen_code(ge_inc_dir, runtime_inc_dir, stub_file)
