# Security POC build config
# Usage:
#   mkdir build_poc && cd build_poc
#   cmake .. -DCMAKE_C_FLAGS="-fsanitize=address -g"
#   make
#   ./poc_top5_after   # should print: Test PASSED
#   ./poc_top6_after   # should print: Test PASSED
#
#   # To reproduce crashes (before fix):
#   cmake .. -DCMAKE_C_FLAGS="-fsanitize=address -g" -DPOC_BEFORE_FIX=ON
#   make
#   ./poc_top5_before  # triggers ASan heap-buffer-overflow
#   ./poc_top6_before  # triggers ASan heap-buffer-overflow

cmake_minimum_required(VERSION 3.16)
project(security_poc C)

set(CMAKE_C_STANDARD 11)

option(POC_BEFORE_FIX "Build vulnerable version to reproduce crash" OFF)

if(POC_BEFORE_FIX)
    set(POC_SUFFIX "before")
    add_compile_definitions(POC_BEFORE_FIX)
else()
    set(POC_SUFFIX "after")
endif()

add_executable(poc_top5_${POC_SUFFIX} poc_top5_utrace_socket_oob.c)
add_executable(poc_top6_${POC_SUFFIX} poc_top6_ktrace_oob.c)
