#include "stream.hpp"
#include "runtime.hpp"
#include "rdma_task.h"

namespace cce {
namespace runtime {
rtError_t SubmitRdmaPiValueModifyTask(
    Stream *const stm, const rtFftsPlusTaskInfo_t *const fftsPlusTaskInfo, const void *deviceDescAlignBuf)
{
    UNUSED(stm);
    UNUSED(fftsPlusTaskInfo);
    UNUSED(deviceDescAlignBuf);
    return RT_ERROR_NONE;
}
}
}
