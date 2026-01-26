#------------------------- public ----------------------------
protobuf_generate(rts_engine_proto rts_engine_proto_c rts_engine_proto_h
                ${CMAKE_CURRENT_SOURCE_DIR}/proto/task.proto
                ${CMAKE_CURRENT_SOURCE_DIR}/proto/om.proto
                TARGET)

set(rts_engine_source
    common/util.cpp
    common/rt_log.cc
    engine/rts_engine.cc
    ops_kernel_store/rts_ops_kernel_info.cc
    ops_kernel_store/rts_ffts_plus_ops_kernel_info.cc
    ops_kernel_store/op/op_factory.cc
    ops_kernel_store/op/op.cc
    ops_kernel_store/op/send_op.cc
    ops_kernel_store/op/recv_op.cc
    ops_kernel_store/op/stream_switch_op.cc
    ops_kernel_store/op/stream_active_op.cc
    ops_kernel_store/op/memcpy_async_op.cc
    ops_kernel_store/op/model_exit_op.cc
    ops_kernel_store/op/stream_merge_op.cc
    ops_kernel_store/op/end_graph_op.cc
    ops_kernel_store/op/stream_switchN_op.cc
    ops_kernel_store/op/memcpy_addr_async_op.cc
    ops_kernel_store/op/cmo_addr_op.cc
    ops_kernel_store/op/label_set_op.cc
    ops_kernel_store/op/label_switch_op.cc
    ops_kernel_store/op/label_goto_op.cc
    ops_kernel_store/op/label_switch_by_index_op.cc
    ops_kernel_store/op/label_goto_ex_op.cc
    ops_kernel_store/op/npu_get_float_status_op.cc
    ops_kernel_store/op/npu_clear_float_status_op.cc
    ops_kernel_store/op/npu_get_float_debug_status_op.cpp
    ops_kernel_store/op/npu_clear_float_debug_status_op.cpp
    graph_optimizer/rts_graph_optimizer.cc
    graph_optimizer/rts_ffts_plus_graph_optimizer.cc
    ${rts_engine_proto_h}
)

set(rts_engine_include
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${RUNTIME_DIR}/inc
    ${RUNTIME_DIR}/inc/aicpu
    ${RUNTIME_DIR}/inc/aicpu/tsd
    ${RUNTIME_DIR}/metadef/inc
    ${RUNTIME_DIR}/inc/external
    ${RUNTIME_DIR}/metadef/inc/external
    ${RUNTIME_DIR}/graphengine/inc/external/ge
    ${RUNTIME_DIR}/graphengine/inc/external
    ${RUNTIME_DIR}/graphengine/inc
    ${RUNTIME_DIR}/parser/inc/enternal/parser
    ${RUNTIME_DIR}/metadef/inc/external/graph
    ${RUNTIME_DIR}/abl/libc_sec/include
    ${RUNTIME_DIR}/graphengine/inc/framework
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../feature/inc/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../feature/inc/soc
    ${CMAKE_CURRENT_SOURCE_DIR}/../feature/inc/utils
    ${CMAKE_BINARY_DIR}/proto/rts_engine_proto
)

set(rts_kernel_builder_src
    ops_kernel_store/rts_ops_kernel_builder.cc
    ops_kernel_store/rts_ffts_plus_ops_kernel_builder.cc
)

#------------------------- rts_engine -------------------------
add_library(rts_engine SHARED
        ${rts_engine_source}
        ${rts_kernel_builder_src}
        ${rts_engine_proto_h}
        ops_kernel_store/op/op_factory.cc
        ops_kernel_store/op/op_ffts_plus_factory.cc
        ops_kernel_store/op/op.cc
        ops_kernel_store/op/send_op.cc
        ops_kernel_store/op/recv_op.cc
        ops_kernel_store/op/recv_notify_op.cc
        ops_kernel_store/op/send_notify_op.cc
        ops_kernel_store/op/stream_switch_op.cc
        ops_kernel_store/op/stream_active_op.cc
        ops_kernel_store/op/memcpy_async_op.cc
        ops_kernel_store/op/model_exit_op.cc
        ops_kernel_store/op/stream_merge_op.cc
        ops_kernel_store/op/end_graph_op.cc
        ops_kernel_store/op/stream_switchN_op.cc
        ops_kernel_store/op/memcpy_addr_async_op.cc
        ops_kernel_store/op/cmo_addr_op.cc
        ops_kernel_store/op/label_set_op.cc
        ops_kernel_store/op/label_switch_op.cc
        ops_kernel_store/op/label_goto_op.cc
        ops_kernel_store/op/label_switch_by_index_op.cc
        ops_kernel_store/op/label_goto_ex_op.cc
        ops_kernel_store/op/npu_get_float_status_op.cc
        ops_kernel_store/op/npu_clear_float_status_op.cc
        ops_kernel_store/op/npu_get_float_debug_status_op.cpp
        ops_kernel_store/op/npu_clear_float_debug_status_op.cpp
        )

add_dependencies(rts_engine rts_engine_proto)

target_include_directories(rts_engine PRIVATE
        ${rts_engine_include}
        ${CMAKE_BINARY_DIR}/proto/rts_engine_proto/
        )

target_compile_options(rts_engine PRIVATE
        -fno-common
        -fno-strict-aliasing
        -Werror
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wextra>
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wno-error=unused-parameter>
        )

target_link_libraries(rts_engine PRIVATE
    $<BUILD_INTERFACE:intf_pub>
    $<BUILD_INTERFACE:mmpa_headers>
    $<BUILD_INTERFACE:msprof_headers>
    $<BUILD_INTERFACE:slog_headers>
    $<BUILD_INTERFACE:tsch_headers>
    $<BUILD_INTERFACE:npu_runtime_headers>
    $<BUILD_INTERFACE:cce_headers>
    $<BUILD_INTERFACE:atrace_headers>
    -Wl,--no-as-needed
    ascend_protobuf
    c_sec
    alog
    graph
    register
    runtime
    -Wl,--as-needed
)

target_compile_definitions(rts_engine PRIVATE
    LOG_CPP
    google=ascend_private
    )

install(TARGETS rts_engine
          LIBRARY DESTINATION lib OPTIONAL
        )

#------------------------- rts_engine_atc -------------------------
add_library(rts_engine_atc SHARED
            ${rts_kernel_builder_src}
            ${rts_engine_source}
            ${rts_engine_proto_h}
            )

add_dependencies(rts_engine_atc rts_engine_proto)

target_include_directories(rts_engine_atc PRIVATE
                    ${rts_engine_include}
                    ${CMAKE_BINARY_DIR}/proto/rts_engine_proto/
                    )

target_compile_definitions(rts_engine_atc PRIVATE
    LOG_CPP
    google=ascend_private
    )

target_compile_options(rts_engine_atc PRIVATE
        -fno-common
        -fno-strict-aliasing
        -Werror
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wextra>
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wno-error=unused-parameter>
        )

target_link_libraries(rts_engine_atc PRIVATE
    $<BUILD_INTERFACE:intf_pub>
    $<BUILD_INTERFACE:mmpa_headers>
    $<BUILD_INTERFACE:msprof_headers>
    $<BUILD_INTERFACE:slog_headers>
    $<BUILD_INTERFACE:tsch_headers>
    $<BUILD_INTERFACE:npu_runtime_headers>
    $<BUILD_INTERFACE:cce_headers>
    $<BUILD_INTERFACE:atrace_headers>
    -Wl,--no-as-needed
    ascend_protobuf
    c_sec
    alog
    graph
    register
    runtime
    -Wl,--as-needed
)

set_target_properties(rts_engine_atc PROPERTIES
    OUTPUT_NAME rts_engine
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/atclib
)

install(TARGETS rts_engine_atc
          LIBRARY DESTINATION lib/atclib OPTIONAL
        )

############ librts_kernel_builder.a ############
add_library(rts_kernel_builder_host_static STATIC
        ${rts_kernel_builder_src}
        ${rts_engine_proto_h}
        )
add_dependencies(rts_kernel_builder_host_static rts_engine_proto)

target_include_directories(rts_kernel_builder_host_static PRIVATE
        ${rts_engine_include}
        ${CMAKE_BINARY_DIR}/proto/rts_engine_proto/
        )

target_compile_options(rts_kernel_builder_host_static PRIVATE
        -fno-common
        -fno-strict-aliasing
        -Werror
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wextra>
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wno-error=unused-parameter>
        )

target_link_libraries(rts_kernel_builder_host_static PRIVATE
        $<BUILD_INTERFACE:intf_pub>
        $<BUILD_INTERFACE:tsch_headers>
        $<BUILD_INTERFACE:npu_runtime_headers> $<BUILD_INTERFACE:cce_headers> graph
        register
        ascend_protobuf
        c_sec
        alog
        )
target_compile_definitions(rts_kernel_builder_host_static PRIVATE
    LOG_CPP
    google=ascend_private
    )

set(SWITCH_BY_INDEX_SOURCE ${CMAKE_CURRENT_LIST_DIR}/op/switch_by_index.cce)
set(SWITCH_BY_INDEX_OBJ    ${CMAKE_CURRENT_BINARY_DIR}/switch_by_index.o)

add_custom_target(switch_by_index
    DEPENDS ${SWITCH_BY_INDEX_OBJ}
    )

add_custom_command(OUTPUT ${SWITCH_BY_INDEX_OBJ}
    COMMAND ${CMAKE_C_COMPILER} ${SWITCH_BY_INDEX_SOURCE} --cce-aicore-only --cce-aicore-arch=dav-n350 -mllvm -cce-aicore-vec-misched=0 -mllvm -cce-aicore-addr-transform -mllvm -cce-aicore-dcci-insert-for-scalar=true -c -o ${SWITCH_BY_INDEX_OBJ}
    )

install(FILES ${SWITCH_BY_INDEX_OBJ}
    DESTINATION lib
    OPTIONAL
    )