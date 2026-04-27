# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

set(LOG_SOURCE_PATH ${TOP_DIR}/src/dfx/log)

set(msnpureportSrc
    ${LOG_SOURCE_PATH}/syslog/msnpureport/report/msnpureport_report.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/msnpureport.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/utils/msnpureport_utils.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/options/msnpureport_options.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/config/msnpureport_config.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/report/msnpureport_filedump.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/report/msnpureport_file_mgr.c
    ${LOG_SOURCE_PATH}/syslog/msnpureport/report/msnpureport_print.c
    ${CMAKE_CURRENT_SOURCE_DIR}/stub/dsmi_stub.c
    ${CMAKE_CURRENT_SOURCE_DIR}/testcase/main.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/testcase/export_ao_log_unittest.cc
)

set(msnpureportInc
    ${TOP_DIR}/include/driver
    ${LIBC_SEC_HEADER}
    ${LOG_SOURCE_PATH}/inc/stackcore
    ${LOG_SOURCE_PATH}/shared
    ${LOG_SOURCE_PATH}/utils
    ${LOG_SOURCE_PATH}/syslog/msnpureport
    ${LOG_SOURCE_PATH}/syslog/msnpureport/report
    ${LOG_SOURCE_PATH}/syslog/msnpureport/utils
    ${LOG_SOURCE_PATH}/syslog/msnpureport/options
    ${LOG_SOURCE_PATH}/syslog/msnpureport/config
    ${LOG_SOURCE_PATH}/syslog/common
    ${LOG_SOURCE_PATH}/syslog/common/pm
    ${LOG_SOURCE_PATH}/syslog/common/config
    ${CMAKE_CURRENT_SOURCE_DIR}/stub
)

add_executable(msnpureport_export_ao_log_utest
    ${msnpureportSrc}
)

target_include_directories(msnpureport_export_ao_log_utest PRIVATE
    ${msnpureportInc}
)

target_compile_definitions(msnpureport_export_ao_log_utest PRIVATE
    _LOG_UT_
    UB_SUPPORT
    __IDE_UT
)

target_link_libraries(msnpureport_export_ao_log_utest PRIVATE
    dl
    $<BUILD_INTERFACE:intf_llt_pub>
    $<BUILD_INTERFACE:mmpa_headers>
    mmpa
    c_sec
)

target_compile_options(msnpureport_export_ao_log_utest PRIVATE
    -Werror
)

set_target_properties(msnpureport_export_ao_log_utest
    PROPERTIES
    OUTPUT_NAME msnpureport_export_ao_log_ut
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/
)

install(TARGETS msnpureport_export_ao_log_utest OPTIONAL
    LIBRARY OPTIONAL DESTINATION lib
    ARCHIVE OPTIONAL DESTINATION lib
)