#ifndef ASCEND_HAL_STUB_H
#define ASCEND_HAL_STUB_H

#include "ascend_hal.h"
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

int32_t log_read_by_type_stub_start(int device_id, char *buf, unsigned int *size, int timeout, enum log_channel_type channel_type);
int32_t log_read_by_type_stub_middle(int device_id, char *buf, unsigned int *size, int timeout, enum log_channel_type channel_type);
int32_t log_read_by_type_stub_end(int device_id, char *buf, unsigned int *size, int timeout, enum log_channel_type channel_type);
int32_t log_read_by_type_stub_null(int device_id, char *buf, unsigned int *size, int timeout, enum log_channel_type channel_type);
int32_t log_read_by_type_stub_size_over(int device_id, char *buf, unsigned int *size, int timeout, enum log_channel_type channel_type);
int32_t log_read_by_type_stub_invalid(int device_id, char *buf, unsigned int *size, int timeout, enum log_channel_type channel_type);

#ifdef __cplusplus
}
#endif // __cplusplus
#endif