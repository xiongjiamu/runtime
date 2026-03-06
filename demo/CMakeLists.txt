# -----------------------------------------------------------------------------------------------------------
# demo/CMakeLists.txt
#
# Builds fork_plog_demo — a standalone executable that reproduces (and
# verifies the fix for) two fork+plog bugs:
#   Bug 1: child log files are named with the parent's PID.
#   Bug 2: parent and child write to the same physical log file.
#
# How to build
# ─────────────
# Add the following line to the root CMakeLists.txt (temporarily, for
# development/verification only — do NOT commit):
#
#     add_subdirectory(demo)         # add after src/dfx/log/liblog
#
# Then rebuild:
#
#     cmake --build <build_dir> --target fork_plog_demo
#
# Or run the convenience script:
#
#     ./demo/run_demo.sh [<build_dir>]
# -----------------------------------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.14)

# ── source ──────────────────────────────────────────────────────────────────
add_executable(fork_plog_demo
    ${CMAKE_CURRENT_SOURCE_DIR}/fork_plog_demo.c
)

# ── includes ─────────────────────────────────────────────────────────────────
# slog_headers provides the public inc/toolchain directory (dlog_pub.h, etc.)
target_include_directories(fork_plog_demo PRIVATE
    $<BUILD_INTERFACE:$<TARGET_PROPERTY:slog_headers,INTERFACE_INCLUDE_DIRECTORIES>>
)

# ── compile options ──────────────────────────────────────────────────────────
target_compile_options(fork_plog_demo PRIVATE
    -g -O0
    -Wall
    -fPIE
    -fstack-protector-strong
)

# ── link ─────────────────────────────────────────────────────────────────────
# 'slog' is the libascendalog shared library; it is built by
# src/dfx/log/liblog and already contains the full plog + dlog stack
# (static_plog_cpp is merged in via --whole-archive).
target_link_libraries(fork_plog_demo PRIVATE
    slog          # provides DlogRecord / DlogFlush / dlog_setlevel / plog
    c_sec
    dl
    rt
    pthread
)

# ── output location ──────────────────────────────────────────────────────────
set_target_properties(fork_plog_demo PROPERTIES
    OUTPUT_NAME               fork_plog_demo
    RUNTIME_OUTPUT_DIRECTORY  ${CMAKE_CURRENT_BINARY_DIR}
)

message(STATUS "[demo] fork_plog_demo target configured")
