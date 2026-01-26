/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 * Description: rt_log.h
 * Create: 2025-04-02
 */

#ifndef CCE_RUNTIME_LOG_H
#define CCE_RUNTIME_LOG_H
#include <cstdint>
#include <string>
namespace cce {
namespace runtime {
constexpr int32_t RT_MAX_LOG_BUF_SIZE = 768;  // slog head Use 256 bytes
void RecordErrorLog(const char *file, const int32_t line, const char *fun, const char *fmt, ...);
void RecordLog(int32_t level, const char *file, const int32_t line, const char *fun, const char *fmt, ...);
}
}
#endif

