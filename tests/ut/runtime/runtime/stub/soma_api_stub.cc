#include "api_impl.hpp"
#include "api_error.hpp"
#include "soma/soma.hpp"

extern "C" void DestroyPoolRegistryImpl_Soma();

namespace cce {
namespace runtime {
rtError_t ApiImpl::StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps)
{
    return SomaApi::StreamMemPoolCreate(memPool, poolProps);
}

rtError_t ApiImpl::StreamMemPoolDestroy(const rtMemPool_t memPool)
{
    return SomaApi::StreamMemPoolDestroy(memPool);
}

rtError_t ApiImpl::StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    return SomaApi::StreamMemPoolSetAttr(memPool, attr, value);
}

rtError_t ApiImpl::StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    return SomaApi::StreamMemPoolGetAttr(memPool, attr, value);
}

rtError_t ApiErrorDecorator::StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps)
{
    return impl_->StreamMemPoolCreate(memPool, poolProps);
}

rtError_t ApiErrorDecorator::StreamMemPoolDestroy(const rtMemPool_t memPool)
{
    return impl_->StreamMemPoolDestroy(memPool);
}

rtError_t ApiErrorDecorator::StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    return impl_->StreamMemPoolSetAttr(memPool, attr, value);
}

rtError_t ApiErrorDecorator::StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    return impl_->StreamMemPoolGetAttr(memPool, attr, value);
}

void DestroyPoolRegistryImpl_Soma()
{
    ::DestroyPoolRegistryImpl_Soma();
}
} // namespace runtime
} // namespace cce
