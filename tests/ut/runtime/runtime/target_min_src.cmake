function(runtimeut_add_min_src_library_from_list target_name src_list_name interface_target)
    set(runtimeut_target_src_list ${${src_list_name}})
    list(REMOVE_ITEM runtimeut_target_src_list ${ARGN})
    add_library(${target_name} STATIC ${runtimeut_target_src_list})
    target_include_directories(
        ${target_name} PUBLIC
        ${TOP_DIR}/src/tprt/inc/external
        ${TOP_DIR}/src/tprt/feature/inc
        ${TOP_DIR}/abl/slog/inc
        ${TOP_DIR}/abl/mmpa/inc
        ${TOP_DIR}/abl/libc_sec/include
    )
    target_compile_definitions(${target_name} PUBLIC
        TEMP_PERFORMANCE
        TEMP_PERFORMANCE_NOT_OUTPUT
    )
    target_link_libraries(${target_name} PRIVATE $<BUILD_INTERFACE:${interface_target}>)
endfunction()

function(runtimeut_add_min_src_library target_name)
    runtimeut_add_min_src_library_from_list(
        ${target_name}
        runtimeut_src_list
        runtime_utest_intf_pub
        ${ARGN}
    )
endfunction()

runtimeut_add_min_src_library(runtimeut_runtime_utest_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library_from_list(runtimeut_runtime_utest_camodel_min_static_lib
    runtimeut_camodel_src_list
    runtime_utest_intf_pub
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)
target_sources(runtimeut_runtime_utest_camodel_min_static_lib PRIVATE
    ${TOP_DIR}/src/runtime/core/src/device/raw_device_res_camodel.cc
)

runtimeut_add_min_src_library_from_list(runtimeut_runtime_camodel_utest_v200_min_static_lib
    runtimeut_camodel_src_list_v200
    runtime_utest_intf_pub
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)
target_sources(runtimeut_runtime_camodel_utest_v200_min_static_lib PRIVATE
    ${TOP_DIR}/src/runtime/core/src/device/raw_device_res_camodel.cc
    ${TOP_DIR}/src/runtime/core/src/task/v200_base/task_proc_func_register.cc
)

function(runtimeut_add_david_min_src_library target_name)
    runtimeut_add_min_src_library_from_list(
        ${target_name}
        runtimeut_david_src_list
        runtime_utest_intf_pub
        ${ARGN}
    )
    target_include_directories(
        ${target_name} PUBLIC
        ${RUNTIME_DIR}/src/inc/runtime
        ${TOP_DIR}/src/inc
    )
    target_compile_definitions(${target_name} PUBLIC XPU_UT)
endfunction()

runtimeut_add_david_min_src_library(runtimeut_runtime_utest_api_david_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_c_xpu.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/dfx/pctrace.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v200/plugin_old_arch.cc
    ${TOP_DIR}/src/tprt/feature/src/tprt_log.cc
)

runtimeut_add_david_min_src_library(runtimeut_runtime_utest_task_david_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_c_xpu.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/dfx/pctrace.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v200/plugin_old_arch.cc
    ${TOP_DIR}/src/tprt/feature/src/tprt_log.cc
)

runtimeut_add_david_min_src_library(runtimeut_runtime_utest_xpu_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/dfx/pctrace.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_model_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_engine_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_api_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_api_ext_others_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_task_normal_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_dfx_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_api_normal_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_api_others_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_dc_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_cloud_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_adc_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)

runtimeut_add_min_src_library(runtimeut_runtime_utest_mini_v3_min_static_lib
    ${TOP_DIR}/src/runtime/api/api_c_context.cc
    ${TOP_DIR}/src/runtime/api/api_c_dqs.cc
    ${TOP_DIR}/src/runtime/api/api_c_event.cc
    ${TOP_DIR}/src/runtime/api/api_c_kernel.cc
    ${TOP_DIR}/src/runtime/api/api_c_mbuf.cc
    ${TOP_DIR}/src/runtime/api/api_c_model.cc
    ${TOP_DIR}/src/runtime/api/api_c_snapshot.cc
    ${TOP_DIR}/src/runtime/api/api_c_soma.cc
    ${TOP_DIR}/src/runtime/api/api_c_uvm.cc
    ${TOP_DIR}/src/runtime/api/api_david.cc
    ${TOP_DIR}/src/runtime/api/api_preload_task.cc
    ${TOP_DIR}/src/runtime/config/910_B_93/dev_info_proc_func.cc
    ${TOP_DIR}/src/runtime/core/src/device/aicpu_err_msg.cc
    ${TOP_DIR}/src/runtime/core/src/plugin_manage/v100/plugin_old_arch.cc
)
