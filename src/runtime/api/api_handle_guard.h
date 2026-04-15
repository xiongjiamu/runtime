#ifndef API_HANDLE_GUARD_H
#define API_HANDLE_GUARD_H

#include <vector>

#include "runtime_handle_guard.h"

namespace cce {
namespace runtime {

rtError_t ValidateModelHandleForApi(rtModel_t handle, Model *&outRealObj, const char_t *callerFuncName);
rtError_t ValidateLabelHandleForApi(rtLabel_t handle, Label *&outRealObj, const char_t *callerFuncName);
rtError_t ValidateLabelHandleArrayForApi(rtLabel_t *handles, size_t count, std::vector<Label *> &outRealObjs,
    const char_t *callerFuncName);

template <typename HandleT, typename ObjectT>
HandleT ExportEmbeddedHandle(ObjectT *realObj)
{
    if (realObj == nullptr) {
        return nullptr;
    } else {
        return RtPtrToPtr<HandleT>(realObj->GetInnerHandle());
    }
}

template <typename HandleT, typename ObjectT>
void StoreOptionalEmbeddedHandle(ObjectT *realObj, HandleT *handleOut)
{
    if (handleOut != nullptr) {
        *handleOut = ExportEmbeddedHandle<HandleT>(realObj);
    }
}

#define RT_VALIDATE_AND_UNWRAP_OBJECT(_handle, _Type, _outPtr, ...)                                  \
    _Type *_outPtr = nullptr;                                                                         \
    do {                                                                                              \
        const rtError_t _ret = cce::runtime::Validate##_Type##HandleForApi((_handle), (_outPtr), __func__); \
        if (_ret != RT_ERROR_NONE) {                                                                  \
            return _ret;                                                                              \
        }                                                                                             \
    } while (false)

#define RT_VALIDATE_AND_UNWRAP_OBJECT_ARRAY(_handles, _count, _Type, _outVec)                               \
    std::vector<_Type *> _outVec;                                                                            \
    do {                                                                                                     \
        const rtError_t _ret =                                                                               \
            cce::runtime::Validate##_Type##HandleArrayForApi((_handles), (_count), (_outVec), __func__); \
        if (_ret != RT_ERROR_NONE) {                                                                         \
            return _ret;                                                                                     \
        }                                                                                                    \
    } while (false)

} // namespace runtime
} // namespace cce

#endif // API_HANDLE_GUARD_H
