#ifndef RUNTIME_RT_FFTS_PLUS_INNER_H
#define RUNTIME_RT_FFTS_PLUS_INNER_H

#include "inner.hpp"

namespace cce {
namespace runtime {
rtError_t rtFftsPlusTaskLaunchWithFlagCtrl(uintptr_t * const ctl, const uint32_t num);
rtError_t rtFftsPlusTaskLaunchCtrl(uintptr_t * const ctl, const uint32_t num);
}
}

#endif
