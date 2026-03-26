#ifndef CCE_RUNTIME_SNAPSHOT_PROCESS_HELPER_HPP
#define CCE_RUNTIME_SNAPSHOT_PROCESS_HELPER_HPP

#include "base.hpp"
#include "context_data_manage.h"

namespace cce {
namespace runtime {
class Device;

rtError_t SnapShotPreProcessBackup(ContextDataManage &ctxMan);
rtError_t SnapShotDeviceRestore();
rtError_t SnapShotResourceRestore(ContextDataManage &ctxMan);
rtError_t SnapShotAclGraphRestore(Device * const dev);
}
}

#endif  // CCE_RUNTIME_SNAPSHOT_PROCESS_HELPER_HPP
