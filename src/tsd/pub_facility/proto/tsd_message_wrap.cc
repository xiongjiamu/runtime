/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "proto/tsd_message_wrap.h"

namespace tsd {

void HDCMessage::CopyFromC(const Tsd__HDCMessage &src)
{
    // Reset primitives/booleans/strings/submessages/repeated
    // Start from a fresh impl and rebuild wrapper state from src.
    tsd__hdcmessage__init(&impl_);

    // Primitives
    impl_.graph_id = src.graph_id;
    impl_.type = src.type;
    impl_.service_type = src.service_type;
    impl_.device_id = src.device_id;
    impl_.real_device_id = src.real_device_id;
    impl_.memory_size = src.memory_size;
    impl_.job_id = src.job_id;
    impl_.update_config_result = src.update_config_result;
    impl_.req_id = src.req_id;
    impl_.tsd_rsp_code = src.tsd_rsp_code;
    impl_.profiling_mode = src.profiling_mode;
    impl_.rank_size = src.rank_size;
    impl_.check_code = src.check_code;
    impl_.vf_id = src.vf_id;
    impl_.device_mode = src.device_mode;
    impl_.sched_policy = src.sched_policy;
    impl_.pid_of_qos = src.pid_of_qos;
    impl_.capability_level = src.capability_level;
    impl_.close_sub_proc_pid = src.close_sub_proc_pid;
    impl_.helper_sub_pid = src.helper_sub_pid;
    impl_.aicpu_sched_mode = src.aicpu_sched_mode;
    impl_.extendpkg_check_code = src.extendpkg_check_code;
    impl_.package_worker_type = src.package_worker_type;
    impl_.package_max_process_time = src.package_max_process_time;
    impl_.package_type = src.package_type;
    impl_.ascendcpppkg_check_code = src.ascendcpppkg_check_code;
    impl_.tsdclient_capability_level = src.tsdclient_capability_level;
    impl_.start_hccp = src.start_hccp;
    impl_.start_cp = src.start_cp;
    impl_.before_send_pkg = src.before_send_pkg;
    impl_.support_adprof = src.support_adprof;
    impl_.asan = src.asan;
    impl_.wait_flag = src.wait_flag;
    impl_.device_idle = src.device_idle;

    // Strings -> owned storage, then point impl_ at storage
    auto dupStr = [](const char *c, std::string &dst, char *&out) {
        if (c == nullptr) { dst.clear(); out = nullptr; return; }
        dst.assign(c);
        out = const_cast<char *>(dst.c_str());
    };
    dupStr(src.remove_file_path, remove_file_path_, impl_.remove_file_path);
    dupStr(src.omfile_name, omfile_name_, impl_.omfile_name);
    dupStr(src.ascend_install_path, ascend_install_path_, impl_.ascend_install_path);
    dupStr(src.host_lib_path, host_lib_path_, impl_.host_lib_path);
    dupStr(src.package_config_hash_code, package_config_hash_code_, impl_.package_config_hash_code);

    // Submessages: the wrapper holds a mutable cached wrapper for each; rebuild fresh.
#define TSD_COPY_SUB(field, Wrapper, assign_body)          \
    field##_.reset();                                      \
    if (src.field != nullptr) {                            \
        field##_ = std::make_unique<Wrapper>();             \
        assign_body                                        \
        impl_.field = field##_->c_impl();                  \
    }
    TSD_COPY_SUB(init_req, InitMsg, { init_req_->set_pid(src.init_req->pid); })
    TSD_COPY_SUB(init_rsp, InitRspMsg, { init_rsp_->set_init_result(src.init_rsp->init_result); })
    TSD_COPY_SUB(start_result_msg, StartResultMsg,
                 { start_result_msg_->set_result(src.start_result_msg->result); })
    TSD_COPY_SUB(proc_sign_pid, ProcessSignPid, {
        proc_sign_pid_->set_proc_pid(src.proc_sign_pid->proc_pid);
        if (src.proc_sign_pid->proc_sign != nullptr) {
            proc_sign_pid_->set_proc_sign(src.proc_sign_pid->proc_sign);
        }
    })
    TSD_COPY_SUB(tdt_element, TDTElement, {
        if (src.tdt_element->channelname != nullptr) {
            tdt_element_->set_channelname(src.tdt_element->channelname);
        }
    })
    TSD_COPY_SUB(channel_name, ChannelName, {
        if (src.channel_name->channel_name != nullptr) {
            channel_name_->set_channel_name(src.channel_name->channel_name);
        }
    })
    TSD_COPY_SUB(tdt_server_exception, TdtServerException,
                 { tdt_server_exception_->set_result(src.tdt_server_exception->result); })
    TSD_COPY_SUB(log_level, LogLevel, {
        if (src.log_level->log_level != nullptr) { log_level_->set_log_level(src.log_level->log_level); }
    })
    TSD_COPY_SUB(ccecpu_log_level, CcecpuLogLevel, {
        if (src.ccecpu_log_level->ccecpu_log_level != nullptr) {
            ccecpu_log_level_->set_ccecpu_log_level(src.ccecpu_log_level->ccecpu_log_level);
        }
    })
    TSD_COPY_SUB(aicpu_log_level, AicpuLogLevel, {
        if (src.aicpu_log_level->aicpu_log_level != nullptr) {
            aicpu_log_level_->set_aicpu_log_level(src.aicpu_log_level->aicpu_log_level);
        }
    })
    TSD_COPY_SUB(error_info, ErrInfo, {
        if (src.error_info->message != nullptr) { error_info_->set_message(src.error_info->message); }
        if (src.error_info->error_log != nullptr) { error_info_->set_error_log(src.error_info->error_log); }
        if (src.error_info->error_code != nullptr) { error_info_->set_error_code(src.error_info->error_code); }
    })
    TSD_COPY_SUB(qs_init_group_name, QsInitGroupName, {
        if (src.qs_init_group_name->qs_init_group_name != nullptr) {
            qs_init_group_name_->set_qs_init_group_name(src.qs_init_group_name->qs_init_group_name);
        }
    })
    TSD_COPY_SUB(ascend_aicpu_path, AscendAicpuPath, {
        if (src.ascend_aicpu_path->ascend_aicpu_path != nullptr) {
            ascend_aicpu_path_->set_ascend_aicpu_path(src.ascend_aicpu_path->ascend_aicpu_path);
        }
    })
    TSD_COPY_SUB(bind_para, BindHostPidPara, {
        bind_para_->set_process_type(src.bind_para->process_type);
        bind_para_->set_device_pid(src.bind_para->device_pid);
        bind_para_->set_host_pid(src.bind_para->host_pid);
    })
    TSD_COPY_SUB(tdt_data_element, TdtDataElemMsg, {
        if (src.tdt_data_element->channel_name != nullptr) {
            tdt_data_element_->set_channel_name(src.tdt_data_element->channel_name);
        }
        tdt_data_element_->set_index(src.tdt_data_element->index);
        tdt_data_element_->set_data_type(src.tdt_data_element->data_type);
        tdt_data_element_->set_label(src.tdt_data_element->label);
        tdt_data_element_->set_data_len(src.tdt_data_element->data_len);
        tdt_data_element_->set_is_block(src.tdt_data_element->is_block != 0);
        tdt_data_element_->set_block_num(src.tdt_data_element->block_num);
        tdt_data_element_->set_head_md5(src.tdt_data_element->head_md5);
        tdt_data_element_->set_tail_md5(src.tdt_data_element->tail_md5);
        if (src.tdt_data_element->tensor_name != nullptr) {
            tdt_data_element_->set_tensor_name(src.tdt_data_element->tensor_name);
        }
        if (src.tdt_data_element->tensor_shape != nullptr) {
            tdt_data_element_->set_tensor_shape(src.tdt_data_element->tensor_shape);
        }
        if (src.tdt_data_element->tensor_type != nullptr) {
            tdt_data_element_->set_tensor_type(src.tdt_data_element->tensor_type);
        }
        tdt_data_element_->set_cnt(src.tdt_data_element->cnt);
        tdt_data_element_->set_current_cnt(src.tdt_data_element->current_cnt);
    })
    TSD_COPY_SUB(helper_sub_proc, HelperSubProcess, {
        helper_sub_proc_->set_process_type(src.helper_sub_proc->process_type);
        helper_sub_proc_->set_sub_proc_pid(src.helper_sub_proc->sub_proc_pid);
        if (src.helper_sub_proc->file_path != nullptr) {
            helper_sub_proc_->set_file_path(src.helper_sub_proc->file_path);
        }
        for (size_t i = 0; i < src.helper_sub_proc->n_env_list; ++i) {
            auto *e = helper_sub_proc_->add_env_list();
            const auto *se = src.helper_sub_proc->env_list[i];
            if (se == nullptr) { continue; }
            if (se->env_name != nullptr) { e->set_env_name(se->env_name); }
            if (se->env_value != nullptr) { e->set_env_value(se->env_value); }
        }
        for (size_t i = 0; i < src.helper_sub_proc->n_ext_param_list; ++i) {
            if (src.helper_sub_proc->ext_param_list[i] != nullptr) {
                helper_sub_proc_->add_ext_param_list(src.helper_sub_proc->ext_param_list[i]);
            }
        }
    })
#undef TSD_COPY_SUB

    // VersionInfo + FeatureList (nested repeated)
    version_info_.reset();
    if (src.version_info != nullptr) {
        version_info_ = std::make_unique<VersionInfo>();
        version_info_->set_version(src.version_info->version);
        for (size_t i = 0; i < src.version_info->n_feature_list; ++i) {
            const auto *sfl = src.version_info->feature_list[i];
            if (sfl == nullptr) { continue; }
            auto *fl = version_info_->add_feature_list();
            fl->set_msg_type(sfl->msg_type);
            for (size_t j = 0; j < sfl->n_feature; ++j) {
                if (sfl->feature[j] != nullptr) { fl->add_feature(sfl->feature[j]); }
            }
        }
        impl_.version_info = version_info_->c_impl();
    }

    // RecvAddressMsg (repeated addrs + repeated DataMemoryInfo)
    recv_addr_msg_.reset();
    if (src.recv_addr_msg != nullptr) {
        recv_addr_msg_ = std::make_unique<RecvAddressMsg>();
        for (size_t i = 0; i < src.recv_addr_msg->n_ctrl_va_address; ++i) {
            recv_addr_msg_->add_ctrl_va_address(src.recv_addr_msg->ctrl_va_address[i]);
        }
        for (size_t i = 0; i < src.recv_addr_msg->n_data_va_address; ++i) {
            const auto *sd = src.recv_addr_msg->data_va_address[i];
            if (sd == nullptr) { continue; }
            auto *d = recv_addr_msg_->add_data_va_address();
            d->set_addr(sd->addr);
            d->set_size(sd->size);
        }
        impl_.recv_addr_msg = recv_addr_msg_->c_impl();
    }

    // Repeated SubProcStatus lists
    sub_proc_status_list_.clear();
    for (size_t i = 0; i < src.n_sub_proc_status_list; ++i) {
        const auto *s = src.sub_proc_status_list[i];
        if (s == nullptr) { continue; }
        auto *w = add_sub_proc_status_list();
        w->set_sub_proc_pid(s->sub_proc_pid);
        w->set_proc_status(s->proc_status);
    }
    close_sub_list_.clear();
    for (size_t i = 0; i < src.n_close_sub_list; ++i) {
        const auto *s = src.close_sub_list[i];
        if (s == nullptr) { continue; }
        auto *w = add_close_sub_list();
        w->set_sub_proc_pid(s->sub_proc_pid);
        w->set_proc_status(s->proc_status);
    }
    sink_pkg_con_list_.clear();
    for (size_t i = 0; i < src.n_sink_pkg_con_list; ++i) {
        const auto *s = src.sink_pkg_con_list[i];
        if (s == nullptr) { continue; }
        auto *w = add_sink_pkg_con_list();
        if (s->package_name != nullptr) { w->set_package_name(s->package_name); }
        w->set_file_dec_dst_dir(s->file_dec_dst_dir);
    }
    package_hash_code_list_.clear();
    for (size_t i = 0; i < src.n_package_hash_code_list; ++i) {
        const auto *s = src.package_hash_code_list[i];
        if (s == nullptr) { continue; }
        auto *w = add_package_hash_code_list();
        if (s->package_name != nullptr) { w->set_package_name(s->package_name); }
        if (s->hash_code != nullptr) { w->set_hash_code(s->hash_code); }
    }
    sub_proc_type_list_.clear();
    for (size_t i = 0; i < src.n_sub_proc_type_list; ++i) {
        sub_proc_type_list_.push_back(src.sub_proc_type_list[i]);
    }
}

}  // namespace tsd
