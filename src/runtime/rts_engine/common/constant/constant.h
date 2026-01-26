/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: constant.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_COMMON_CONSTANT_CONSTANT_H_
#define RTS_ENGINE_COMMON_CONSTANT_CONSTANT_H_

#include <string>

namespace cce {
namespace runtime {
// engine name
const std::string RTS_ENGINE_NAME = "DNN_VM_RTS";
const std::string RTS_OP_KERNEL_LIB_NAME = "DNN_VM_RTS_OP_STORE";
const std::string RTS_GRAPH_OPTIMIZER_LIB_NAME = "DNN_VM_RTS_GRAPH_OPTIMIZER_STORE";

// rts ffts plus engine name
const std::string RTS_FFTS_PLUS_ENGINE_NAME = "DNN_VM_RTS_FFTS_PLUS";
const std::string RTS_FFTS_PLUS_OP_KERNEL_LIB_NAME = "DNN_VM_RTS_FFTS_PLUS_OP_STORE";
const std::string RTS_FFTS_PLUS_GRAPH_OPTIMIZER_LIB_NAME = "DNN_VM_RTS_FFTS_PLUS_GRAPH_OPTIMIZER_STORE";

// attr name for send op event id
const std::string ATTR_NAME_SEND_ATTR_EVENT_ID = "event_id";
// attr name for recv op event id
const std::string ATTR_NAME_RECV_ATTR_EVENT_ID = "event_id";

// attr name for send op notify id
const std::string ATTR_NAME_SEND_ATTR_NOTIFY_ID = "notify_id";
// attr name for recv op notify id
const std::string ATTR_NAME_RECV_ATTR_NOTIFY_ID = "notify_id";

}  // namespace runtime
}  // namespace cce

#endif  // GE_RTS_ENGINE_COMMON_CONSTANT_CONSTANT_H_
