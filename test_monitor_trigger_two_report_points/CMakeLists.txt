cmake_minimum_required(VERSION 3.16)
project(test_monitor_trigger_two_report_points CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT DEFINED ENV{ASCEND_CANN_PACKAGE_PATH})
    message(FATAL_ERROR "ASCEND_CANN_PACKAGE_PATH is not set")
endif()

if(NOT DEFINED ENV{SOC_VERSION})
    message(FATAL_ERROR "SOC_VERSION is not set")
endif()

if(NOT DEFINED ENV{ASCENDC_CMAKE_DIR})
    message(FATAL_ERROR "ASCENDC_CMAKE_DIR is not set")
endif()

set(ASCEND_CANN_PACKAGE_PATH $ENV{ASCEND_CANN_PACKAGE_PATH})
set(SOC_VERSION $ENV{SOC_VERSION})
set(ASCENDC_CMAKE_DIR $ENV{ASCENDC_CMAKE_DIR})

include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)

include_directories(
    ${CMAKE_SOURCE_DIR}/../example
    ${ASCEND_CANN_PACKAGE_PATH}/include
    ${ASCEND_CANN_PACKAGE_PATH}/pkg_inc/runtime/runtime
)

add_executable(test_monitor_trigger_two_report_points main.cpp)
target_link_libraries(test_monitor_trigger_two_report_points
    ${ASCEND_CANN_PACKAGE_PATH}/lib64/libascendcl.so
)

ascendc_add_custom_op_kernel(
    KERNEL_SRC_FILES
        ${CMAKE_SOURCE_DIR}/../example/kernel_func/error_OP.cpp
    KERNEL_HEADER_FILES
        ${CMAKE_SOURCE_DIR}/../example/kernel_func/kernel_ops.h
)