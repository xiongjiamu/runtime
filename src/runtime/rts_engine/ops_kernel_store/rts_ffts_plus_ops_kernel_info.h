/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: rts_ffts_plus_ops_kernel_info.h
 * Create: 2022-11-28
 */

#ifndef RTS_ENGINE_OPS_KERNEL_STORE_RTS_FFTS_PLUS_OPS_KERNEL_INFO_H
#define RTS_ENGINE_OPS_KERNEL_STORE_RTS_FFTS_PLUS_OPS_KERNEL_INFO_H

#include <map>
#include <string>

#include "common/opskernel/ops_kernel_info_store.h"

namespace cce {
namespace runtime {
using std::map;
using std::string;

class RtsFftsPlusOpsKernelInfoStore : public ge::OpsKernelInfoStore {
public:
    RtsFftsPlusOpsKernelInfoStore() = default;

    ~RtsFftsPlusOpsKernelInfoStore() override = default;

    /**
     * Initialize related resources of the rts kernel info store
     * @return status whether this operation success
     */
    ge::Status Initialize(const map<string, string> &options) override;

    /**
     * Release related resources of the rts kernel info store
     * @return status whether this operation success
     */
    ge::Status Finalize() override;

    /**
     * Check to see if an operator is fully supported or partially supported.
     * @param opDesc OpDesc information
     * @param reason unsupported reason
     * @return bool value indicate whether the operator is fully supported
     */
    bool CheckSupported(const ge::OpDescPtr &opDesc, std::string &reason) const override;

    /**
     * Returns the full operator information.
     * @param infos reference of a map,
     *        contain operator's name and detailed information
     */
    void GetAllOpsKernelInfo(map<string, ge::OpInfo> &infos) const override;

    /**
     * Create session
     * @param session_options Session Options
     * @return status whether this operation success
     */
    ge::Status CreateSession(const map<string, string> &sessionOptions) override;

    /**
     * Destroy session
     * @param session_options Session Options
     * @return status whether this operation success
     */
    ge::Status DestroySession(const map<string, string> &sessionOptions) override;

    // Copy prohibited
    RtsFftsPlusOpsKernelInfoStore(const RtsFftsPlusOpsKernelInfoStore &opsKernelStore) = delete;

    // Move prohibited
    RtsFftsPlusOpsKernelInfoStore(const RtsFftsPlusOpsKernelInfoStore &&opsKernelStore) = delete;

    // Copy prohibited
    RtsFftsPlusOpsKernelInfoStore &operator=(const RtsFftsPlusOpsKernelInfoStore &opsKernelStore) = delete;

    // Move prohibited
    RtsFftsPlusOpsKernelInfoStore &operator=(RtsFftsPlusOpsKernelInfoStore &&opsKernelStore) = delete;

private:
    // store op name and OpInfo key-value pair
    map<string, ge::OpInfo> opInfoMap_;
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_FFTS_PLUS_OPS_KERNEL_INFO_H
