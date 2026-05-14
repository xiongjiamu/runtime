#ifndef CCE_RUNTIME_API_ERROR_ACLGRAPH_HPP
#define CCE_RUNTIME_API_ERROR_ACLGRAPH_HPP

#include "base.hpp"

namespace cce {
namespace runtime {
class Api;
class Context;
class Event;
class Stream;

rtError_t HandleCaptureStreamWaitEvent(Api *impl, Stream *stm, Event *evt, uint32_t timeout,
    Context *curCtx, Stream *curStm, bool &handled);
rtError_t HandleCaptureEventRecord(Api *impl, Event *evt, Stream *stm, Context *curCtx,
    Stream *curStm, bool &handled);
rtError_t HandleCaptureEventReset(Event *evt, Stream *stm, Context *curCtx, Stream *curStm, bool &handled);
} // namespace runtime
} // namespace cce

#endif // CCE_RUNTIME_API_ERROR_ACLGRAPH_HPP
