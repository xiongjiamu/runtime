/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 *
 * tsd_message_wrap.h -- C++ facade wrapping the protobuf-c-generated
 * tsd_message.pb-c.{h,c}. Exposes the same API shape as the former
 * libprotobuf-generated tsd_message.pb.h so existing call sites in
 * src/tsd/ compile unchanged. Memory is managed by the wrappers; all
 * pack/unpack goes through protobuf-c runtime (no libprotobuf dependency).
 */
#ifndef TSD_PUB_FACILITY_PROTO_TSD_MESSAGE_WRAP_H
#define TSD_PUB_FACILITY_PROTO_TSD_MESSAGE_WRAP_H

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "proto/tsd_message.pb-c.h"

namespace tsd {

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------
namespace wrap_detail {
inline char *DupCStr(const std::string &s, std::string &storage)
{
    storage = s;
    return const_cast<char *>(storage.c_str());
}
}  // namespace wrap_detail

// ---------------------------------------------------------------------------
// Simple leaf messages (only primitives + strings, no sub/repeated)
// ---------------------------------------------------------------------------
class InitMsg {
public:
    InitMsg() { tsd__init_msg__init(&impl_); }
    Tsd__InitMsg *c_impl() { return &impl_; }
    const Tsd__InitMsg *c_impl() const { return &impl_; }
    void set_pid(int32_t v) { impl_.pid = v; }
    int32_t pid() const { return impl_.pid; }
private:
    Tsd__InitMsg impl_{};
};

class InitRspMsg {
public:
    InitRspMsg() { tsd__init_rsp_msg__init(&impl_); }
    Tsd__InitRspMsg *c_impl() { return &impl_; }
    const Tsd__InitRspMsg *c_impl() const { return &impl_; }
    void set_init_result(uint32_t v) { impl_.init_result = v; }
    uint32_t init_result() const { return impl_.init_result; }
private:
    Tsd__InitRspMsg impl_{};
};

class StartResultMsg {
public:
    StartResultMsg() { tsd__start_result_msg__init(&impl_); }
    Tsd__StartResultMsg *c_impl() { return &impl_; }
    const Tsd__StartResultMsg *c_impl() const { return &impl_; }
    void set_result(uint32_t v) { impl_.result = v; }
    uint32_t result() const { return impl_.result; }
private:
    Tsd__StartResultMsg impl_{};
};

class ProcessSignPid {
public:
    ProcessSignPid() { tsd__process_sign_pid__init(&impl_); }
    Tsd__ProcessSignPid *c_impl() { return &impl_; }
    const Tsd__ProcessSignPid *c_impl() const { return &impl_; }
    void set_proc_pid(uint32_t v) { impl_.proc_pid = v; }
    uint32_t proc_pid() const { return impl_.proc_pid; }
    void set_proc_sign(const std::string &v) { impl_.proc_sign = wrap_detail::DupCStr(v, proc_sign_); }
    const char *proc_sign() const { return impl_.proc_sign ? impl_.proc_sign : ""; }
private:
    Tsd__ProcessSignPid impl_{};
    std::string proc_sign_;
};

class ChannelName {
public:
    ChannelName() { tsd__channel_name__init(&impl_); }
    Tsd__ChannelName *c_impl() { return &impl_; }
    const Tsd__ChannelName *c_impl() const { return &impl_; }
    void set_channel_name(const std::string &v) { impl_.channel_name = wrap_detail::DupCStr(v, channel_name_); }
    const char *channel_name() const { return impl_.channel_name ? impl_.channel_name : ""; }
private:
    Tsd__ChannelName impl_{};
    std::string channel_name_;
};

class TDTElement {
public:
    TDTElement() { tsd__tdtelement__init(&impl_); }
    Tsd__TDTElement *c_impl() { return &impl_; }
    const Tsd__TDTElement *c_impl() const { return &impl_; }
    void set_channelname(const std::string &v) { impl_.channelname = wrap_detail::DupCStr(v, channelname_); }
    const char *channelname() const { return impl_.channelname ? impl_.channelname : ""; }
private:
    Tsd__TDTElement impl_{};
    std::string channelname_;
};

class QsInitGroupName {
public:
    QsInitGroupName() { tsd__qs_init_group_name__init(&impl_); }
    Tsd__QsInitGroupName *c_impl() { return &impl_; }
    const Tsd__QsInitGroupName *c_impl() const { return &impl_; }
    void set_qs_init_group_name(const std::string &v) { impl_.qs_init_group_name = wrap_detail::DupCStr(v, data_); }
    const char *qs_init_group_name() const { return impl_.qs_init_group_name ? impl_.qs_init_group_name : ""; }
private:
    Tsd__QsInitGroupName impl_{};
    std::string data_;
};
using qsInitGroupName = QsInitGroupName;

class TdtServerException {
public:
    TdtServerException() { tsd__tdt_server_exception__init(&impl_); }
    Tsd__TdtServerException *c_impl() { return &impl_; }
    const Tsd__TdtServerException *c_impl() const { return &impl_; }
    void set_result(uint32_t v) { impl_.result = v; }
    uint32_t result() const { return impl_.result; }
private:
    Tsd__TdtServerException impl_{};
};

class LogLevel {
public:
    LogLevel() { tsd__log_level__init(&impl_); }
    Tsd__LogLevel *c_impl() { return &impl_; }
    const Tsd__LogLevel *c_impl() const { return &impl_; }
    void set_log_level(const std::string &v) { impl_.log_level = wrap_detail::DupCStr(v, data_); }
    const char *log_level() const { return impl_.log_level ? impl_.log_level : ""; }
private:
    Tsd__LogLevel impl_{};
    std::string data_;
};

class CcecpuLogLevel {
public:
    CcecpuLogLevel() { tsd__ccecpu_log_level__init(&impl_); }
    Tsd__CcecpuLogLevel *c_impl() { return &impl_; }
    const Tsd__CcecpuLogLevel *c_impl() const { return &impl_; }
    void set_ccecpu_log_level(const std::string &v) { impl_.ccecpu_log_level = wrap_detail::DupCStr(v, data_); }
    const char *ccecpu_log_level() const { return impl_.ccecpu_log_level ? impl_.ccecpu_log_level : ""; }
private:
    Tsd__CcecpuLogLevel impl_{};
    std::string data_;
};

class AicpuLogLevel {
public:
    AicpuLogLevel() { tsd__aicpu_log_level__init(&impl_); }
    Tsd__AicpuLogLevel *c_impl() { return &impl_; }
    const Tsd__AicpuLogLevel *c_impl() const { return &impl_; }
    void set_aicpu_log_level(const std::string &v) { impl_.aicpu_log_level = wrap_detail::DupCStr(v, data_); }
    const char *aicpu_log_level() const { return impl_.aicpu_log_level ? impl_.aicpu_log_level : ""; }
private:
    Tsd__AicpuLogLevel impl_{};
    std::string data_;
};

class ErrInfo {
public:
    ErrInfo() { tsd__err_info__init(&impl_); }
    Tsd__ErrInfo *c_impl() { return &impl_; }
    const Tsd__ErrInfo *c_impl() const { return &impl_; }
    void set_message(const std::string &v) { impl_.message = wrap_detail::DupCStr(v, message_); }
    void set_error_log(const std::string &v) { impl_.error_log = wrap_detail::DupCStr(v, error_log_); }
    void set_error_code(const std::string &v) { impl_.error_code = wrap_detail::DupCStr(v, error_code_); }
    const char *message() const { return impl_.message ? impl_.message : ""; }
    const char *error_log() const { return impl_.error_log ? impl_.error_log : ""; }
    const char *error_code() const { return impl_.error_code ? impl_.error_code : ""; }
private:
    Tsd__ErrInfo impl_{};
    std::string message_, error_log_, error_code_;
};

class AscendAicpuPath {
public:
    AscendAicpuPath() { tsd__ascend_aicpu_path__init(&impl_); }
    Tsd__AscendAicpuPath *c_impl() { return &impl_; }
    const Tsd__AscendAicpuPath *c_impl() const { return &impl_; }
    void set_ascend_aicpu_path(const std::string &v) { impl_.ascend_aicpu_path = wrap_detail::DupCStr(v, data_); }
    const char *ascend_aicpu_path() const { return impl_.ascend_aicpu_path ? impl_.ascend_aicpu_path : ""; }
private:
    Tsd__AscendAicpuPath impl_{};
    std::string data_;
};

class BindHostPidPara {
public:
    BindHostPidPara() { tsd__bind_host_pid_para__init(&impl_); }
    Tsd__BindHostPidPara *c_impl() { return &impl_; }
    const Tsd__BindHostPidPara *c_impl() const { return &impl_; }
    void set_process_type(uint32_t v) { impl_.process_type = v; }
    void set_device_pid(int32_t v) { impl_.device_pid = v; }
    void set_host_pid(int32_t v) { impl_.host_pid = v; }
    uint32_t process_type() const { return impl_.process_type; }
    int32_t device_pid() const { return impl_.device_pid; }
    int32_t host_pid() const { return impl_.host_pid; }
private:
    Tsd__BindHostPidPara impl_{};
};

class EnvPara {
public:
    EnvPara() { tsd__env_para__init(&impl_); }
    Tsd__EnvPara *c_impl() { return &impl_; }
    const Tsd__EnvPara *c_impl() const { return &impl_; }
    void set_env_name(const std::string &v) { impl_.env_name = wrap_detail::DupCStr(v, env_name_); }
    void set_env_value(const std::string &v) { impl_.env_value = wrap_detail::DupCStr(v, env_value_); }
    const char *env_name() const { return impl_.env_name ? impl_.env_name : ""; }
    const char *env_value() const { return impl_.env_value ? impl_.env_value : ""; }
private:
    Tsd__EnvPara impl_{};
    std::string env_name_, env_value_;
};

class SubProcStatus {
public:
    SubProcStatus() { tsd__sub_proc_status__init(&impl_); }
    Tsd__SubProcStatus *c_impl() { return &impl_; }
    const Tsd__SubProcStatus *c_impl() const { return &impl_; }
    void set_sub_proc_pid(uint32_t v) { impl_.sub_proc_pid = v; }
    void set_proc_status(uint32_t v) { impl_.proc_status = v; }
    uint32_t sub_proc_pid() const { return impl_.sub_proc_pid; }
    uint32_t proc_status() const { return impl_.proc_status; }
private:
    Tsd__SubProcStatus impl_{};
};

class SinkPackageConfig {
public:
    SinkPackageConfig() { tsd__sink_package_config__init(&impl_); }
    Tsd__SinkPackageConfig *c_impl() { return &impl_; }
    const Tsd__SinkPackageConfig *c_impl() const { return &impl_; }
    void set_package_name(const std::string &v) { impl_.package_name = wrap_detail::DupCStr(v, package_name_); }
    void set_file_dec_dst_dir(uint32_t v) { impl_.file_dec_dst_dir = v; }
    const char *package_name() const { return impl_.package_name ? impl_.package_name : ""; }
    uint32_t file_dec_dst_dir() const { return impl_.file_dec_dst_dir; }
private:
    Tsd__SinkPackageConfig impl_{};
    std::string package_name_;
};

class SinkPackageHashCodeInfo {
public:
    SinkPackageHashCodeInfo() { tsd__sink_package_hash_code_info__init(&impl_); }
    Tsd__SinkPackageHashCodeInfo *c_impl() { return &impl_; }
    const Tsd__SinkPackageHashCodeInfo *c_impl() const { return &impl_; }
    void set_package_name(const std::string &v) { impl_.package_name = wrap_detail::DupCStr(v, package_name_); }
    void set_hash_code(const std::string &v) { impl_.hash_code = wrap_detail::DupCStr(v, hash_code_); }
    const char *package_name() const { return impl_.package_name ? impl_.package_name : ""; }
    const char *hash_code() const { return impl_.hash_code ? impl_.hash_code : ""; }
private:
    Tsd__SinkPackageHashCodeInfo impl_{};
    std::string package_name_, hash_code_;
};

class TdtDataElemMsg {
public:
    TdtDataElemMsg() { tsd__tdt_data_elem_msg__init(&impl_); }
    Tsd__TdtDataElemMsg *c_impl() { return &impl_; }
    const Tsd__TdtDataElemMsg *c_impl() const { return &impl_; }
    void set_channel_name(const std::string &v) { impl_.channel_name = wrap_detail::DupCStr(v, channel_name_); }
    void set_index(uint64_t v) { impl_.index = v; }
    void set_data_type(uint64_t v) { impl_.data_type = v; }
    void set_label(uint64_t v) { impl_.label = v; }
    void set_data_len(uint64_t v) { impl_.data_len = v; }
    void set_is_block(bool v) { impl_.is_block = v ? 1 : 0; }
    void set_block_num(uint64_t v) { impl_.block_num = v; }
    void set_head_md5(uint64_t v) { impl_.head_md5 = v; }
    void set_tail_md5(uint64_t v) { impl_.tail_md5 = v; }
    void set_tensor_name(const std::string &v) { impl_.tensor_name = wrap_detail::DupCStr(v, tensor_name_); }
    void set_tensor_shape(const std::string &v) { impl_.tensor_shape = wrap_detail::DupCStr(v, tensor_shape_); }
    void set_tensor_type(const std::string &v) { impl_.tensor_type = wrap_detail::DupCStr(v, tensor_type_); }
    void set_cnt(uint32_t v) { impl_.cnt = v; }
    void set_current_cnt(uint32_t v) { impl_.current_cnt = v; }
    const char *channel_name() const { return impl_.channel_name ? impl_.channel_name : ""; }
    uint64_t index() const { return impl_.index; }
    uint64_t data_type() const { return impl_.data_type; }
    uint64_t label() const { return impl_.label; }
    uint64_t data_len() const { return impl_.data_len; }
    bool is_block() const { return impl_.is_block != 0; }
    uint64_t block_num() const { return impl_.block_num; }
    uint64_t head_md5() const { return impl_.head_md5; }
    uint64_t tail_md5() const { return impl_.tail_md5; }
    const char *tensor_name() const { return impl_.tensor_name ? impl_.tensor_name : ""; }
    const char *tensor_shape() const { return impl_.tensor_shape ? impl_.tensor_shape : ""; }
    const char *tensor_type() const { return impl_.tensor_type ? impl_.tensor_type : ""; }
    uint32_t cnt() const { return impl_.cnt; }
    uint32_t current_cnt() const { return impl_.current_cnt; }
private:
    Tsd__TdtDataElemMsg impl_{};
    std::string channel_name_, tensor_name_, tensor_shape_, tensor_type_;
};

// ---------------------------------------------------------------------------
// HelperSubProcess (has repeated EnvPara env_list + repeated string ext_param_list)
// ---------------------------------------------------------------------------
class HelperSubProcess {
public:
    HelperSubProcess() { tsd__helper_sub_process__init(&impl_); }
    Tsd__HelperSubProcess *c_impl() { Sync(); return &impl_; }
    const Tsd__HelperSubProcess *c_impl() const { const_cast<HelperSubProcess *>(this)->Sync(); return &impl_; }
    void set_process_type(uint32_t v) { impl_.process_type = v; }
    void set_sub_proc_pid(uint32_t v) { impl_.sub_proc_pid = v; }
    void set_file_path(const std::string &v) { impl_.file_path = wrap_detail::DupCStr(v, file_path_); }
    EnvPara *add_env_list()
    {
        env_list_.emplace_back(std::make_unique<EnvPara>());
        return env_list_.back().get();
    }
    void add_ext_param_list(const std::string &s) { ext_param_storage_.emplace_back(s); }
    const char *file_path() const { return impl_.file_path ? impl_.file_path : ""; }
    uint32_t process_type() const { return impl_.process_type; }
    uint32_t sub_proc_pid() const { return impl_.sub_proc_pid; }
private:
    void Sync()
    {
        env_ptrs_.clear();
        env_ptrs_.reserve(env_list_.size());
        for (auto &e : env_list_) {
            env_ptrs_.push_back(e->c_impl());
        }
        impl_.n_env_list = env_ptrs_.size();
        impl_.env_list = env_ptrs_.empty() ? nullptr : env_ptrs_.data();

        ext_ptrs_.clear();
        ext_ptrs_.reserve(ext_param_storage_.size());
        for (auto &s : ext_param_storage_) {
            ext_ptrs_.push_back(const_cast<char *>(s.c_str()));
        }
        impl_.n_ext_param_list = ext_ptrs_.size();
        impl_.ext_param_list = ext_ptrs_.empty() ? nullptr : ext_ptrs_.data();
    }
    Tsd__HelperSubProcess impl_{};
    std::string file_path_;
    std::vector<std::unique_ptr<EnvPara>> env_list_;
    std::vector<Tsd__EnvPara *> env_ptrs_;
    std::vector<std::string> ext_param_storage_;
    std::vector<char *> ext_ptrs_;
};

// ---------------------------------------------------------------------------
// RecvAddressMsg (repeated uint64 + repeated DataMemoryInfo)
// ---------------------------------------------------------------------------
class DataMemoryInfo {
public:
    DataMemoryInfo() { tsd__data_memory_info__init(&impl_); }
    Tsd__DataMemoryInfo *c_impl() { return &impl_; }
    const Tsd__DataMemoryInfo *c_impl() const { return &impl_; }
    void set_addr(uint64_t v) { impl_.addr = v; }
    void set_size(uint32_t v) { impl_.size = v; }
    uint64_t addr() const { return impl_.addr; }
    uint32_t size() const { return impl_.size; }
private:
    Tsd__DataMemoryInfo impl_{};
};

class RecvAddressMsg {
public:
    RecvAddressMsg() { tsd__recv_address_msg__init(&impl_); }
    Tsd__RecvAddressMsg *c_impl() { Sync(); return &impl_; }
    const Tsd__RecvAddressMsg *c_impl() const { const_cast<RecvAddressMsg *>(this)->Sync(); return &impl_; }
    void add_ctrl_va_address(uint64_t v) { ctrl_addrs_.push_back(v); }
    DataMemoryInfo *add_data_va_address()
    {
        data_addrs_.emplace_back(std::make_unique<DataMemoryInfo>());
        return data_addrs_.back().get();
    }
private:
    void Sync()
    {
        impl_.n_ctrl_va_address = ctrl_addrs_.size();
        impl_.ctrl_va_address = ctrl_addrs_.empty() ? nullptr : ctrl_addrs_.data();
        data_ptrs_.clear();
        data_ptrs_.reserve(data_addrs_.size());
        for (auto &d : data_addrs_) { data_ptrs_.push_back(d->c_impl()); }
        impl_.n_data_va_address = data_ptrs_.size();
        impl_.data_va_address = data_ptrs_.empty() ? nullptr : data_ptrs_.data();
    }
    Tsd__RecvAddressMsg impl_{};
    std::vector<uint64_t> ctrl_addrs_;
    std::vector<std::unique_ptr<DataMemoryInfo>> data_addrs_;
    std::vector<Tsd__DataMemoryInfo *> data_ptrs_;
};

// ---------------------------------------------------------------------------
// HDCMessage (the big one)
// ---------------------------------------------------------------------------
class HDCMessage {
public:
    using MsgType = Tsd__HDCMessage__MsgType;

    // Mirror MsgType enum constants (INIT, INIT_RSP, ...) via static constexpr
    // so call sites using `HDCMessage::TEST_HDC_SEND` continue to compile.
    // The enum values map directly to TSD__HDCMESSAGE__MSG_TYPE__*.
    // Provided via macro below.
#define TSD_HDCMSG_ENUM(name) \
    static constexpr MsgType name = TSD__HDCMESSAGE__MSG_TYPE__##name
    TSD_HDCMSG_ENUM(INIT);
    TSD_HDCMSG_ENUM(INIT_RSP);
    TSD_HDCMSG_ENUM(CREATE_MEMORYPOOL);
    TSD_HDCMSG_ENUM(DESTORY_MEMORYPOOL);
    TSD_HDCMSG_ENUM(START_RESULT);
    TSD_HDCMSG_ENUM(TSD_START_PROC_MSG);
    TSD_HDCMSG_ENUM(TSD_CLOSE_PROC_MSG);
    TSD_HDCMSG_ENUM(TSD_START_PROC_RSP);
    TSD_HDCMSG_ENUM(TSD_CLOSE_PROC_RSP);
    TSD_HDCMSG_ENUM(SOCKET_CLOSED);
    TSD_HDCMSG_ENUM(RELEASE_ADDR);
    TSD_HDCMSG_ENUM(START_FAST_RECV);
    TSD_HDCMSG_ENUM(DESTROY_RESULT);
    TSD_HDCMSG_ENUM(TEST_HDC_SEND);
    TSD_HDCMSG_ENUM(TEST_HDC_RSP);
    TSD_HDCMSG_ENUM(TSD_CHECK_PACKAGE);
    TSD_HDCMSG_ENUM(TSD_CHECK_PACKAGE_RSP);
    TSD_HDCMSG_ENUM(TSD_CHECK_PACKAGE_RETRY);
    TSD_HDCMSG_ENUM(TSD_CHECK_PACKAGE_RETRY_RSP);
    TSD_HDCMSG_ENUM(TSD_CLOSE_SUB_PROC);
    TSD_HDCMSG_ENUM(TSD_CLOSE_SUB_PROC_RSP);
    TSD_HDCMSG_ENUM(TSD_CLOSE_SUB_PROC_LIST);
    TSD_HDCMSG_ENUM(TSD_CLOSE_SUB_PROC_LIST_RSP);
    TSD_HDCMSG_ENUM(TSD_DRV_BIND_HOST_PID);
    TSD_HDCMSG_ENUM(TSD_DRV_BIND_HOST_PID_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_CANN_HS_CHECKCODE);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_CANN_HS_CHECKCODE_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_DSHAPE_CHECKCODE);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_DSHAPE_CHECKCODE_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_PACKAGE_CHECKCODE_NORMAL);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_PACKAGE_CHECKCODE_NORMAL_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_RUNTIME_CHECKCODE);
    TSD_HDCMSG_ENUM(TSD_GET_DEVICE_RUNTIME_CHECKCODE_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_PID_QOS);
    TSD_HDCMSG_ENUM(TSD_GET_PID_QOS_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_SUB_PROC_STATUS);
    TSD_HDCMSG_ENUM(TSD_GET_SUB_PROC_STATUS_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_SUPPORT_ADPROF);
    TSD_HDCMSG_ENUM(TSD_GET_SUPPORT_ADPROF_RSP);
    TSD_HDCMSG_ENUM(TSD_GET_SUPPORT_CAPABILITY_LEVEL);
    TSD_HDCMSG_ENUM(TSD_GET_SUPPORT_CAPABILITY_LEVEL_RSP);
    TSD_HDCMSG_ENUM(TSD_OM_PKG_DECOMPRESS_STATUS);
    TSD_HDCMSG_ENUM(TSD_OM_PKG_DECOMPRESS_STATUS_RSP);
    TSD_HDCMSG_ENUM(TSD_OPEN_SUB_PROC);
    TSD_HDCMSG_ENUM(TSD_OPEN_SUB_PROC_RSP);
    TSD_HDCMSG_ENUM(TSD_REMOVE_FILE);
    TSD_HDCMSG_ENUM(TSD_REMOVE_FILE_RSP);
    TSD_HDCMSG_ENUM(TSD_START_QS_MSG);
    TSD_HDCMSG_ENUM(TSD_SUPPORT_OM_INNER_DEC);
    TSD_HDCMSG_ENUM(TSD_SUPPORT_OM_INNER_DEC_RSP);
    TSD_HDCMSG_ENUM(TSD_UPDATE_PACKAGE_PROCESS_CONFIG);
    TSD_HDCMSG_ENUM(TSD_UPDATE_PACKAGE_PROCESS_CONFIG_RSP);
    TSD_HDCMSG_ENUM(TSD_UPDATE_PROIFILING_MSG);
    TSD_HDCMSG_ENUM(TSD_UPDATE_PROIFILING_RSP);
    TSD_HDCMSG_ENUM(CHANNEL_NAME);
    TSD_HDCMSG_ENUM(ENLARGE_RECV_POOL);
    TSD_HDCMSG_ENUM(ENLARGE_RESULT);
    TSD_HDCMSG_ENUM(HDC_RECV_ERROR);
    TSD_HDCMSG_ENUM(REDUCE_RECV_POOL);
    TSD_HDCMSG_ENUM(REDUCE_RESULT);
    TSD_HDCMSG_ENUM(RESET_CONFIG);
    TSD_HDCMSG_ENUM(RESET_CONFIG_RESULT);
    TSD_HDCMSG_ENUM(TDT_ELEMENT);
    TSD_HDCMSG_ENUM(TDT_END_OF_SEQUENCE);
    TSD_HDCMSG_ENUM(TDT_NORMAL_CHANNEL_SEND);
    TSD_HDCMSG_ENUM(TDT_PIDMSG_RESULT);
    TSD_HDCMSG_ENUM(TDT_SERVER_CLOSE_HDC);
    TSD_HDCMSG_ENUM(TDT_SERVER_EXCEPTION);
    TSD_HDCMSG_ENUM(TUNING_DATA_TRANSFER);
    TSD_HDCMSG_ENUM(UPDATE_MEMORY_SIZE);
    TSD_HDCMSG_ENUM(UPDATE_RECV_POOL);
#undef TSD_HDCMSG_ENUM
    // Additional enum values accessed by name in source are exposed via
    // the alias below: callers may also write `HDCMessage::MsgType::TEST_HDC_SEND`
    // which resolves through the underlying C enum.

    HDCMessage()
    {
        tsd__hdcmessage__init(&impl_);
        version_info_ = std::make_unique<VersionInfo>();
    }
    ~HDCMessage() = default;
    HDCMessage(const HDCMessage &) = delete;
    HDCMessage &operator=(const HDCMessage &) = delete;
    HDCMessage(HDCMessage &&) = default;
    HDCMessage &operator=(HDCMessage &&) = default;

    // ---- primitives ----
#define TSD_HDCMSG_PRIM(Ty, name)                        \
    void set_##name(Ty v) { impl_.name = v; }             \
    Ty name() const { return impl_.name; }
    TSD_HDCMSG_PRIM(uint32_t, graph_id)
    TSD_HDCMSG_PRIM(uint32_t, service_type)
    TSD_HDCMSG_PRIM(uint32_t, device_id)
    TSD_HDCMSG_PRIM(uint32_t, real_device_id)
    TSD_HDCMSG_PRIM(uint32_t, memory_size)
    TSD_HDCMSG_PRIM(uint64_t, job_id)
    TSD_HDCMSG_PRIM(uint32_t, update_config_result)
    TSD_HDCMSG_PRIM(uint64_t, req_id)
    TSD_HDCMSG_PRIM(uint32_t, tsd_rsp_code)
    TSD_HDCMSG_PRIM(uint32_t, profiling_mode)
    TSD_HDCMSG_PRIM(uint32_t, rank_size)
    TSD_HDCMSG_PRIM(uint32_t, check_code)
    TSD_HDCMSG_PRIM(int32_t, vf_id)
    TSD_HDCMSG_PRIM(uint32_t, device_mode)
    TSD_HDCMSG_PRIM(uint64_t, sched_policy)
    TSD_HDCMSG_PRIM(int64_t, pid_of_qos)
    TSD_HDCMSG_PRIM(uint32_t, capability_level)
    TSD_HDCMSG_PRIM(uint32_t, close_sub_proc_pid)
    TSD_HDCMSG_PRIM(uint32_t, helper_sub_pid)
    TSD_HDCMSG_PRIM(uint32_t, aicpu_sched_mode)
    TSD_HDCMSG_PRIM(uint32_t, extendpkg_check_code)
    TSD_HDCMSG_PRIM(uint32_t, package_worker_type)
    TSD_HDCMSG_PRIM(uint32_t, package_max_process_time)
    TSD_HDCMSG_PRIM(uint32_t, package_type)
    TSD_HDCMSG_PRIM(uint32_t, ascendcpppkg_check_code)
    TSD_HDCMSG_PRIM(uint32_t, tsdclient_capability_level)
#undef TSD_HDCMSG_PRIM

    // bool-ish fields (stored as protobuf_c_boolean = int)
#define TSD_HDCMSG_BOOL(name)                                         \
    void set_##name(bool v) { impl_.name = v ? 1 : 0; }                \
    bool name() const { return impl_.name != 0; }
    TSD_HDCMSG_BOOL(start_hccp)
    TSD_HDCMSG_BOOL(start_cp)
    TSD_HDCMSG_BOOL(before_send_pkg)
    TSD_HDCMSG_BOOL(support_adprof)
    TSD_HDCMSG_BOOL(asan)
    TSD_HDCMSG_BOOL(wait_flag)
    TSD_HDCMSG_BOOL(device_idle)
#undef TSD_HDCMSG_BOOL

    // type (MsgType)
    void set_type(MsgType t) { impl_.type = t; }
    MsgType type() const { return impl_.type; }

    // ---- string primitives ----
    void set_remove_file_path(const std::string &v)
    { impl_.remove_file_path = wrap_detail::DupCStr(v, remove_file_path_); }
    const char *remove_file_path() const { return impl_.remove_file_path ? impl_.remove_file_path : ""; }

    void set_omfile_name(const std::string &v)
    { impl_.omfile_name = wrap_detail::DupCStr(v, omfile_name_); }
    const char *omfile_name() const { return impl_.omfile_name ? impl_.omfile_name : ""; }

    void set_ascend_install_path(const std::string &v)
    { impl_.ascend_install_path = wrap_detail::DupCStr(v, ascend_install_path_); }
    const char *ascend_install_path() const { return impl_.ascend_install_path ? impl_.ascend_install_path : ""; }

    void set_host_lib_path(const std::string &v)
    { impl_.host_lib_path = wrap_detail::DupCStr(v, host_lib_path_); }
    const char *host_lib_path() const { return impl_.host_lib_path ? impl_.host_lib_path : ""; }

    void set_package_config_hash_code(const std::string &v)
    { impl_.package_config_hash_code = wrap_detail::DupCStr(v, package_config_hash_code_); }
    const char *package_config_hash_code() const
    { return impl_.package_config_hash_code ? impl_.package_config_hash_code : ""; }

    // ---- sub-message mutable accessors (lazy-create) ----
#define TSD_HDCMSG_MUT(Ty, name, lower)                       \
    Ty *mutable_##name()                                      \
    {                                                         \
        if (!name##_) { name##_ = std::make_unique<Ty>(); }    \
        impl_.name = name##_->c_impl();                       \
        return name##_.get();                                 \
    }                                                         \
    const Ty &name() const                                    \
    {                                                         \
        if (!name##_) {                                       \
            name##_ = std::make_unique<Ty>();                 \
        }                                                     \
        return *name##_;                                      \
    }
    // Note: we maintain wrappers even for read of absent fields to keep API uniform.
    // The lazy-create on const getter is necessary because callers access
    // `msg.version_info().version()` even before set.
    TSD_HDCMSG_MUT(InitMsg, init_req, init_req)
    TSD_HDCMSG_MUT(InitRspMsg, init_rsp, init_rsp)
    TSD_HDCMSG_MUT(StartResultMsg, start_result_msg, start_result_msg)
    TSD_HDCMSG_MUT(ProcessSignPid, proc_sign_pid, proc_sign_pid)
    TSD_HDCMSG_MUT(RecvAddressMsg, recv_addr_msg, recv_addr_msg)
    TSD_HDCMSG_MUT(TDTElement, tdt_element, tdt_element)
    TSD_HDCMSG_MUT(ChannelName, channel_name, channel_name)
    TSD_HDCMSG_MUT(TdtServerException, tdt_server_exception, tdt_server_exception)
    TSD_HDCMSG_MUT(TdtDataElemMsg, tdt_data_element, tdt_data_element)
    TSD_HDCMSG_MUT(LogLevel, log_level, log_level)
    TSD_HDCMSG_MUT(CcecpuLogLevel, ccecpu_log_level, ccecpu_log_level)
    TSD_HDCMSG_MUT(AicpuLogLevel, aicpu_log_level, aicpu_log_level)
    TSD_HDCMSG_MUT(ErrInfo, error_info, error_info)
    TSD_HDCMSG_MUT(QsInitGroupName, qs_init_group_name, qs_init_group_name)
    TSD_HDCMSG_MUT(AscendAicpuPath, ascend_aicpu_path, ascend_aicpu_path)
    TSD_HDCMSG_MUT(BindHostPidPara, bind_para, bind_para)
    TSD_HDCMSG_MUT(HelperSubProcess, helper_sub_proc, helper_sub_proc)
#undef TSD_HDCMSG_MUT

    // VersionInfo has nested FeatureList — defined below as nested class.
    class VersionInfo {
    public:
        class FeatureList {
        public:
            FeatureList() { tsd__hdcmessage__version_info__feature_list__init(&impl_); }
            Tsd__HDCMessage__VersionInfo__FeatureList *c_impl() { Sync(); return &impl_; }
            const Tsd__HDCMessage__VersionInfo__FeatureList *c_impl() const
            { const_cast<FeatureList *>(this)->Sync(); return &impl_; }
            void set_msg_type(MsgType t) { impl_.msg_type = t; }
            MsgType msg_type() const { return impl_.msg_type; }
            void add_feature(const std::string &s) { features_.emplace_back(s); }
            size_t feature_size() const { return features_.size(); }
            const std::string &feature(size_t i) const { return features_[i]; }
        private:
            void Sync()
            {
                feature_ptrs_.clear();
                feature_ptrs_.reserve(features_.size());
                for (auto &s : features_) {
                    feature_ptrs_.push_back(const_cast<char *>(s.c_str()));
                }
                impl_.n_feature = feature_ptrs_.size();
                impl_.feature = feature_ptrs_.empty() ? nullptr : feature_ptrs_.data();
            }
            Tsd__HDCMessage__VersionInfo__FeatureList impl_{};
            std::vector<std::string> features_;
            std::vector<char *> feature_ptrs_;
        };
        VersionInfo() { tsd__hdcmessage__version_info__init(&impl_); }
        Tsd__HDCMessage__VersionInfo *c_impl() { Sync(); return &impl_; }
        const Tsd__HDCMessage__VersionInfo *c_impl() const
        { const_cast<VersionInfo *>(this)->Sync(); return &impl_; }
        void set_version(uint32_t v) { impl_.version = v; }
        uint32_t version() const { return impl_.version; }
        FeatureList *add_feature_list()
        {
            feature_lists_.emplace_back(std::make_unique<FeatureList>());
            return feature_lists_.back().get();
        }
        size_t feature_list_size() const { return feature_lists_.size(); }
        const FeatureList &feature_list(size_t i) const { return *feature_lists_[i]; }
    private:
        void Sync()
        {
            fl_ptrs_.clear();
            fl_ptrs_.reserve(feature_lists_.size());
            for (auto &f : feature_lists_) {
                fl_ptrs_.push_back(f->c_impl());
            }
            impl_.n_feature_list = fl_ptrs_.size();
            impl_.feature_list = fl_ptrs_.empty() ? nullptr : fl_ptrs_.data();
        }
        Tsd__HDCMessage__VersionInfo impl_{};
        std::vector<std::unique_ptr<FeatureList>> feature_lists_;
        std::vector<Tsd__HDCMessage__VersionInfo__FeatureList *> fl_ptrs_;
    };

    VersionInfo *mutable_version_info()
    {
        if (!version_info_) { version_info_ = std::make_unique<VersionInfo>(); }
        impl_.version_info = version_info_->c_impl();
        return version_info_.get();
    }
    const VersionInfo &version_info() const
    {
        if (!version_info_) { version_info_ = std::make_unique<VersionInfo>(); }
        return *version_info_;
    }

    // ---- repeated sub-messages ----
    SubProcStatus *add_sub_proc_status_list()
    {
        sub_proc_status_list_.emplace_back(std::make_unique<SubProcStatus>());
        return sub_proc_status_list_.back().get();
    }
    SubProcStatus *add_close_sub_list()
    {
        close_sub_list_.emplace_back(std::make_unique<SubProcStatus>());
        return close_sub_list_.back().get();
    }
    SinkPackageConfig *add_sink_pkg_con_list()
    {
        sink_pkg_con_list_.emplace_back(std::make_unique<SinkPackageConfig>());
        return sink_pkg_con_list_.back().get();
    }
    SinkPackageHashCodeInfo *add_package_hash_code_list()
    {
        package_hash_code_list_.emplace_back(std::make_unique<SinkPackageHashCodeInfo>());
        return package_hash_code_list_.back().get();
    }
    void add_sub_proc_type_list(uint32_t v) { sub_proc_type_list_.push_back(v); }

    size_t sub_proc_status_list_size() const { return sub_proc_status_list_.size(); }
    const SubProcStatus &sub_proc_status_list(size_t i) const { return *sub_proc_status_list_[i]; }
    size_t close_sub_list_size() const { return close_sub_list_.size(); }
    const SubProcStatus &close_sub_list(size_t i) const { return *close_sub_list_[i]; }
    size_t sink_pkg_con_list_size() const { return sink_pkg_con_list_.size(); }
    const SinkPackageConfig &sink_pkg_con_list(size_t i) const { return *sink_pkg_con_list_[i]; }
    size_t package_hash_code_list_size() const { return package_hash_code_list_.size(); }
    const SinkPackageHashCodeInfo &package_hash_code_list(size_t i) const
    { return *package_hash_code_list_[i]; }
    size_t sub_proc_type_list_size() const { return sub_proc_type_list_.size(); }
    uint32_t sub_proc_type_list(size_t i) const { return sub_proc_type_list_[i]; }

    // ---- serialization ----
    size_t ByteSizeLong() const
    {
        const_cast<HDCMessage *>(this)->Sync();
        return tsd__hdcmessage__get_packed_size(&impl_);
    }
    bool SerializePartialToArray(void *buf, int32_t size) const
    {
        const_cast<HDCMessage *>(this)->Sync();
        size_t need = tsd__hdcmessage__get_packed_size(&impl_);
        if (static_cast<int32_t>(need) > size) { return false; }
        (void)tsd__hdcmessage__pack(&impl_, static_cast<uint8_t *>(buf));
        return true;
    }
    bool SerializeToArray(void *buf, int32_t size) const { return SerializePartialToArray(buf, size); }

    bool ParseFromArray(const void *buf, int32_t size)
    {
        Tsd__HDCMessage *parsed = tsd__hdcmessage__unpack(nullptr, static_cast<size_t>(size),
            static_cast<const uint8_t *>(buf));
        if (parsed == nullptr) { return false; }
        CopyFromC(*parsed);
        tsd__hdcmessage__free_unpacked(parsed, nullptr);
        return true;
    }

private:
    // Sync pointer arrays / impl_ fields from wrapper state prior to pack.
    void Sync()
    {
        // repeated SubProcStatus sub_proc_status_list
        sub_proc_status_ptrs_.clear();
        sub_proc_status_ptrs_.reserve(sub_proc_status_list_.size());
        for (auto &s : sub_proc_status_list_) { sub_proc_status_ptrs_.push_back(s->c_impl()); }
        impl_.n_sub_proc_status_list = sub_proc_status_ptrs_.size();
        impl_.sub_proc_status_list = sub_proc_status_ptrs_.empty() ? nullptr : sub_proc_status_ptrs_.data();

        close_sub_ptrs_.clear();
        close_sub_ptrs_.reserve(close_sub_list_.size());
        for (auto &s : close_sub_list_) { close_sub_ptrs_.push_back(s->c_impl()); }
        impl_.n_close_sub_list = close_sub_ptrs_.size();
        impl_.close_sub_list = close_sub_ptrs_.empty() ? nullptr : close_sub_ptrs_.data();

        sink_pkg_ptrs_.clear();
        sink_pkg_ptrs_.reserve(sink_pkg_con_list_.size());
        for (auto &s : sink_pkg_con_list_) { sink_pkg_ptrs_.push_back(s->c_impl()); }
        impl_.n_sink_pkg_con_list = sink_pkg_ptrs_.size();
        impl_.sink_pkg_con_list = sink_pkg_ptrs_.empty() ? nullptr : sink_pkg_ptrs_.data();

        pkg_hash_ptrs_.clear();
        pkg_hash_ptrs_.reserve(package_hash_code_list_.size());
        for (auto &s : package_hash_code_list_) { pkg_hash_ptrs_.push_back(s->c_impl()); }
        impl_.n_package_hash_code_list = pkg_hash_ptrs_.size();
        impl_.package_hash_code_list = pkg_hash_ptrs_.empty() ? nullptr : pkg_hash_ptrs_.data();

        impl_.n_sub_proc_type_list = sub_proc_type_list_.size();
        impl_.sub_proc_type_list = sub_proc_type_list_.empty() ? nullptr : sub_proc_type_list_.data();

        // submessages: if wrapper exists, ensure impl_ pointer is fresh
        if (init_req_) { impl_.init_req = init_req_->c_impl(); }
        if (init_rsp_) { impl_.init_rsp = init_rsp_->c_impl(); }
        if (start_result_msg_) { impl_.start_result_msg = start_result_msg_->c_impl(); }
        if (proc_sign_pid_) { impl_.proc_sign_pid = proc_sign_pid_->c_impl(); }
        if (recv_addr_msg_) { impl_.recv_addr_msg = recv_addr_msg_->c_impl(); }
        if (tdt_element_) { impl_.tdt_element = tdt_element_->c_impl(); }
        if (channel_name_) { impl_.channel_name = channel_name_->c_impl(); }
        if (tdt_server_exception_) { impl_.tdt_server_exception = tdt_server_exception_->c_impl(); }
        if (tdt_data_element_) { impl_.tdt_data_element = tdt_data_element_->c_impl(); }
        if (log_level_) { impl_.log_level = log_level_->c_impl(); }
        if (ccecpu_log_level_) { impl_.ccecpu_log_level = ccecpu_log_level_->c_impl(); }
        if (aicpu_log_level_) { impl_.aicpu_log_level = aicpu_log_level_->c_impl(); }
        if (error_info_) { impl_.error_info = error_info_->c_impl(); }
        if (qs_init_group_name_) { impl_.qs_init_group_name = qs_init_group_name_->c_impl(); }
        if (ascend_aicpu_path_) { impl_.ascend_aicpu_path = ascend_aicpu_path_->c_impl(); }
        if (bind_para_) { impl_.bind_para = bind_para_->c_impl(); }
        if (helper_sub_proc_) { impl_.helper_sub_proc = helper_sub_proc_->c_impl(); }
        if (version_info_) { impl_.version_info = version_info_->c_impl(); }
    }

    // Deep-copy a received Tsd__HDCMessage into wrapper state.
    // Only implemented for scalar / primitive/boolean/string fields and
    // commonly-inspected submessages. For less common fields we only copy
    // the impl's scalar; wrapper accessor getters read impl_ for primitives
    // directly so this is safe for most usage.
    void CopyFromC(const Tsd__HDCMessage &src);

    Tsd__HDCMessage impl_{};
    std::string remove_file_path_, omfile_name_, ascend_install_path_,
                host_lib_path_, package_config_hash_code_;
    // submessages owned by wrapper (mutable so const getters can lazy-create)
    mutable std::unique_ptr<InitMsg> init_req_;
    mutable std::unique_ptr<InitRspMsg> init_rsp_;
    mutable std::unique_ptr<StartResultMsg> start_result_msg_;
    mutable std::unique_ptr<ProcessSignPid> proc_sign_pid_;
    mutable std::unique_ptr<RecvAddressMsg> recv_addr_msg_;
    mutable std::unique_ptr<TDTElement> tdt_element_;
    mutable std::unique_ptr<ChannelName> channel_name_;
    mutable std::unique_ptr<TdtServerException> tdt_server_exception_;
    mutable std::unique_ptr<TdtDataElemMsg> tdt_data_element_;
    mutable std::unique_ptr<LogLevel> log_level_;
    mutable std::unique_ptr<CcecpuLogLevel> ccecpu_log_level_;
    mutable std::unique_ptr<AicpuLogLevel> aicpu_log_level_;
    mutable std::unique_ptr<ErrInfo> error_info_;
    mutable std::unique_ptr<QsInitGroupName> qs_init_group_name_;
    mutable std::unique_ptr<AscendAicpuPath> ascend_aicpu_path_;
    mutable std::unique_ptr<BindHostPidPara> bind_para_;
    mutable std::unique_ptr<HelperSubProcess> helper_sub_proc_;
    mutable std::unique_ptr<VersionInfo> version_info_;
    // repeated
    std::vector<std::unique_ptr<SubProcStatus>> sub_proc_status_list_;
    std::vector<Tsd__SubProcStatus *> sub_proc_status_ptrs_;
    std::vector<std::unique_ptr<SubProcStatus>> close_sub_list_;
    std::vector<Tsd__SubProcStatus *> close_sub_ptrs_;
    std::vector<std::unique_ptr<SinkPackageConfig>> sink_pkg_con_list_;
    std::vector<Tsd__SinkPackageConfig *> sink_pkg_ptrs_;
    std::vector<std::unique_ptr<SinkPackageHashCodeInfo>> package_hash_code_list_;
    std::vector<Tsd__SinkPackageHashCodeInfo *> pkg_hash_ptrs_;
    std::vector<uint32_t> sub_proc_type_list_;
};

}  // namespace tsd

#endif  // TSD_PUB_FACILITY_PROTO_TSD_MESSAGE_WRAP_H
