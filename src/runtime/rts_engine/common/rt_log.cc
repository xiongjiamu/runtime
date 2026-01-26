/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 * Description: rt_log.cc
 * Create: 2025-04-02
 */

#include "rt_log.h"
#include "toolchain/slog.h"
#include "securec.h"
#if (!defined(WIN32)) && (!defined(CFG_DEV_PLATFORM_PC))
#include "error_manager.h"
#endif
#include "mmpa/mmpa_api.h"
namespace cce {
namespace runtime {
void RecordErrorLog(const char *file, const int32_t line, const char *fun, const char *fmt, ...)
{
    if (file == nullptr || fun == nullptr || fmt == nullptr) {
        return;
    }
    char buf[RT_MAX_LOG_BUF_SIZE] = {0};
#if (!defined(WIN32)) && (!defined(CFG_DEV_PLATFORM_PC))
    std::string err = ErrorManager::GetInstance().GetLogHeader();
#else
    std::string err = " ";
#endif
    va_list arg;
    va_start(arg, fmt);
    int ret = vsnprintf_truncated_s(buf, RT_MAX_LOG_BUF_SIZE, fmt, arg);
    va_end(arg);
    if (ret > 0) {
        DlogRecord(static_cast<int32_t>(RUNTIME), DLOG_ERROR, "[%s:%d]%d %s:%s%s",
            file, line, mmGetTid(), fun, err.c_str(), buf);
    }
    return;
}

void RecordLog(int32_t level, const char *file, const int32_t line, const char *fun, const char *fmt, ...)
{
    if (file == nullptr || fun == nullptr || fmt == nullptr) {
        return;
    }
    // To keep the same performance as the original one, the log level is verified by the caller.
    char buf[RT_MAX_LOG_BUF_SIZE] = {0};
    va_list arg;
    va_start(arg, fmt);
    int ret = vsnprintf_truncated_s(buf, RT_MAX_LOG_BUF_SIZE, fmt, arg);
    va_end(arg);
    if (ret > 0) {
        DlogRecord(static_cast<int32_t>(RUNTIME), level, "[%s:%d] %d %s:%s", file, line, mmGetTid(), fun, buf);
    }
    return;
}
}  // namespace runtime
}  // namespace cce
