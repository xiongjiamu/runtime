/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
// [ENGINE_ERROR_RECTIFICATION] 整改总结：本文件需整改5处
// 整改位置：Line 43, 64, 81, 90, 113
// 整改类型：内部错误语法整改3处，用户错误整改1处（EE1013），驱动接口保持1处
#include "package_rebuilder.hpp"
#include "engine.hpp"
#include "runtime.hpp"
#include "securec.h"
#include "profiler.hpp"
#include "task.hpp"
#include "error_message_manage.hpp"
#include "errcode_manage.hpp"
#include "task_info.hpp"
#include "task_res.hpp"
#include "thread_local_container.hpp"
#include "atrace_log.hpp"

namespace cce {
namespace runtime {
PackageRebuilder::~PackageRebuilder()
{
    for (auto &iter : rptPkgTbl_) {
        if (iter.second != nullptr) {
            free(iter.second);
            iter.second = nullptr;
        }
    }
}

bool PackageRebuilder::PackageReportReceive(const rtTaskReport_t * const report, uint8_t * const package,
                                            const size_t pkgLen, const TaskInfo * const reportTask)
{
    const uint16_t streamId = static_cast<uint16_t>((static_cast<uint32_t>(report->streamID)) |
                              (static_cast<uint32_t>(report->streamIDEx) << RT_STREAM_ID_OFFSET));
    const uint8_t packageReportNum = reportTask->pkgStat[report->packageType].packageReportNum;
    if (likely(packageReportNum == 1U)) {
        if (unlikely((report->SOP == 0U) || (report->EOP == 0U))) {
            // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - Report SOP/EOP flag缺失是内部逻辑错误
            // 原因: Report数据包格式错误是底层上报问题，不应由用户感知
            // 当前使用: RT_LOG_INNER_MSG (上报内部错误)
            // 整改建议: 改为 RT_LOG_ERROR（仅日志，不上报结构化错误），因为这是内部防御性编程
            // 注意: RT_LOG_INNER_MSG 会上报结构化错误，需要确认是否应该上报
            // zxx 接受
            RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report missing SOP/EOP flag, "
                "SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,"
                "payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu",
                report->SOP, report->MOP, report->EOP, report->packageType, streamId, report->taskID,
                report->payLoad, report->SQ_id, report->phase, report->SQ_head);
            return false;
        }
        *(RtPtrToPtr<uint32_t *>(package)) = report->payLoad;
        // get task id for model execute failed
        *(RtPtrToPtr<uint32_t *>(package) + 1U) = report->reserved;
        // get stream id high bit for model execute failed
        *(RtPtrToPtr<uint32_t *>(package) + 2U) = report->faultStreamIDEx;
        return true;
    }

    const uint64_t reportHashVal =
        static_cast<uint64_t>(REPORT_HASH_KEY(report->taskID, streamId, report->packageType));
    rtPackageBuf_t *pkgBuf = rptPkgTbl_[reportHashVal];

    if (report->SOP != 0U) {
        if (report->MOP != 0U) {
            // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - Report MOP flag无效是内部逻辑错误
            // 原因: SOP和MOP同时存在是异常状态，不应由用户感知
            // 当前使用: RT_LOG_INNER_MSG (上报内部错误)
            // 整改建议: 改为 RT_LOG_ERROR（仅日志，不上报结构化错误）
            // zxx 接受
            RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report invalid MOP flag, "
                "SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,"
                "payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu",
                report->SOP, report->MOP, report->EOP, report->packageType, streamId, report->taskID,
                report->payLoad, report->SQ_id, report->phase, report->SQ_head);
            return false;
        }
        if (pkgBuf != nullptr) {
            RT_LOG(RT_LOG_INFO, "Package rebuild: missing EOP report in last task! recvNum:%u expectNum:%u",
                   static_cast<uint32_t>(pkgBuf->len), static_cast<uint32_t>(packageReportNum));
            free(pkgBuf);
            pkgBuf = nullptr;
            (void)rptPkgTbl_.erase(reportHashVal);
        }

        const size_t packageBufLen = (packageReportNum + 1U) * sizeof(uint32_t);
        pkgBuf = static_cast<rtPackageBuf_t *>(malloc(packageBufLen));
        // [ENGINE_ERROR_RECTIFICATION] 整改建议：用户错误 - malloc失败是资源不足（内存分配失败）
        // 原代码使用: COND_PROC_RETURN_ERROR + RT_LOG_INNER_DETAIL_MSG (上报内部错误)
        // 应改为: COND_RETURN_AND_MSG_OUTER (用户错误)
        // 错误码: ErrorCode::EE1013 (内存分配失败)
        // Arglist匹配: func, buf_size
        // 语法检查: 当前消息 "Report rebuilder memory alloc fail" 应为 "Failed to allocate memory for report rebuilder"
        // 整改示例:
        // if (pkgBuf == nullptr) {
        //     COND_RETURN_AND_MSG_OUTER(true, false, ErrorCode::EE1013, __func__,
        //         std::to_string(packageBufLen).c_str());
        // }
        // zxx 接受
        COND_PROC_RETURN_ERROR(pkgBuf == nullptr, false,
                               RT_LOG_INNER_DETAIL_MSG(RT_SYSTEM_INNER_ERROR, {"target", "size"},
                                            {"pkgBuf", std::to_string(packageBufLen)});,
                               "Report rebuilder memory alloc fail, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,"
                               "task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu.",
                               report->SOP, report->MOP, report->EOP, report->packageType, streamId, report->taskID,
                               report->payLoad, report->SQ_id, report->phase, report->SQ_head);
        const errno_t rc = memset_s(pkgBuf, packageBufLen, 0, packageBufLen);
        if (rc != EOK) {
            // [ENGINE_ERROR_RECTIFICATION] 保持不变：驱动接口报错 - memset_s失败
            // 原因: 驱动接口报错使用 RT_LOG_CALL_MSG，符合整改规范
            // 整改规范: 驱动接口报错调用 DRV_MALLOC_ERROR_PROCESS，外部调用只能使用 RT_LOG() 打印日志
            // 当前使用: RT_LOG_CALL_MSG (正确，符合规范)
            // 错误码: 不上报结构化错误（仅日志）
            // zxx 不接受 使用标准函数？
            RT_LOG_CALL_MSG(ERR_MODULE_SYSTEM, "Report rebuilder memory set zero fail, "
                "SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,"
                "payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu"
                ",retCode=%d,size=%zu(bytes).", report->SOP, report->MOP, report->EOP, report->packageType,
                streamId, report->taskID, report->payLoad, report->SQ_id, report->phase, report->SQ_head,
                rc, packageBufLen);
            free(pkgBuf);
            pkgBuf = nullptr;
            return false;
        }

        rptPkgTbl_[reportHashVal] = pkgBuf;
    }

    if (pkgBuf != nullptr) {
        if (static_cast<uint32_t>(pkgBuf->len) < static_cast<uint32_t>(packageReportNum)) {
            pkgBuf->buf[pkgBuf->len] = report->payLoad;
        }
        pkgBuf->len++;
    }

    if (report->EOP != 0U) {
        if (pkgBuf == nullptr) {
            // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - Report rebuilder memory not found
            // 原因: 内存未找到是内部状态错误，不应由用户感知
            // 当前使用: RT_LOG_INNER_MSG (上报内部错误)
            // 整改建议: 改为 RT_LOG_ERROR（仅日志，不上报结构化错误）
            // 注意: 这是防御性编程，理论上不应出现
            // zxx 接受
            RT_LOG_INNER_MSG(RT_LOG_ERROR,
                "Report rebuilder memory not found, "
                "SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,"
                "sq_id=%hu,phase=%hu,sq_head=%hu",
                report->SOP, report->MOP, report->EOP, report->packageType, streamId, report->taskID,
                report->payLoad, report->SQ_id, report->phase, report->SQ_head);
            (void)rptPkgTbl_.erase(reportHashVal);
            return false;
        }
        if (static_cast<uint32_t>(packageReportNum) != static_cast<uint32_t>(pkgBuf->len)) {
            RT_LOG(RT_LOG_INFO, "Package rebuild: missing MOP report in current task! recvNum:%u expectNum:%u",
                   static_cast<uint32_t>(pkgBuf->len), static_cast<uint32_t>(packageReportNum));
            free(pkgBuf);
            pkgBuf = nullptr;
            (void)rptPkgTbl_.erase(reportHashVal);
            return false;
        }
        const errno_t ret = memcpy_s(package, pkgLen, pkgBuf->buf, pkgBuf->len * sizeof(uint32_t));
        COND_LOG_ERROR(ret != EOK,
                       "memcpy_s failed,SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,"
                       "payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu, retCode=%d, copySize=%zu(bytes),"
                       "targetSize=%zu(bytes)",
                       report->SOP, report->MOP, report->EOP, report->packageType, streamId, report->taskID,
                       report->payLoad, report->SQ_id, report->phase, report->SQ_head, ret,
                       pkgBuf->len * sizeof(uint32_t), pkgLen);

        free(pkgBuf);
        pkgBuf = nullptr;
        (void)rptPkgTbl_.erase(reportHashVal);
        return true;
    }
    return false;
}
}  // namespace runtime
}  // namespace cce