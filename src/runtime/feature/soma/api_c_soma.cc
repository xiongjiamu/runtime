#include "global_state_manager.hpp"
#include "rt_inner_mem.h"
#include "soma.hpp"
#include "stream_mem_pool.hpp"
#include "api_c.h"

#ifdef __cplusplus
extern "C" {
#endif

// rtMemPool* functions
VISIBILITY_DEFAULT
rtError_t rtMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps)
{
    GLOBAL_STATE_WAIT_IF_LOCKED();
    // Lazy initialization of PoolRegistry (instead of in runtime.cc)
    const rtError_t initErr = cce::runtime::PoolRegistry::Instance().Init();
    if (initErr != RT_ERROR_NONE) {
        return initErr;
    }
    TIMESTAMP_BEGIN(rtMemPoolCreate);
    const rtError_t error = cce::runtime::SomaApi::StreamMemPoolCreate(memPool, poolProps);
    TIMESTAMP_END(rtMemPoolCreate);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtMemPoolDestroy(const rtMemPool_t memPool)
{
    GLOBAL_STATE_WAIT_IF_LOCKED();
    TIMESTAMP_BEGIN(rtMemPoolDestroy);
    const rtError_t error = cce::runtime::SomaApi::StreamMemPoolDestroy(memPool);
    TIMESTAMP_END(rtMemPoolCreate);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    GLOBAL_STATE_WAIT_IF_LOCKED();
    TIMESTAMP_BEGIN(rtMemPoolSetAttr);
    const rtError_t error = cce::runtime::SomaApi::StreamMemPoolSetAttr(memPool, attr, value);
    TIMESTAMP_END(rtMemPoolSetAttr);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    GLOBAL_STATE_WAIT_IF_LOCKED();
    TIMESTAMP_BEGIN(rtMemPoolSetAttr);
    const rtError_t error = cce::runtime::SomaApi::StreamMemPoolGetAttr(memPool, attr, value);
    TIMESTAMP_END(rtMemPoolSetAttr);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
void DestroyPoolRegistryImpl()
{
    cce::runtime::PoolRegistry::DestroyPoolRegistry();
}

void DestroyPoolRegistryImpl_Soma()
{
    cce::runtime::PoolRegistry::DestroyPoolRegistry();
}

#ifdef __cplusplus
}
#endif
