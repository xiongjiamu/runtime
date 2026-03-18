rtError_t ApiErrorDecorator::EventCreate(Event ** const evt, const uint64_t flag)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);

    constexpr uint32_t maxFlag = RT_EVENT_FLAG_MAX;
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((flag & maxFlag) == 0U) || (flag > maxFlag), 
        RT_ERROR_INVALID_VALUE, flag, "(0, " + std::to_string(maxFlag) + "]");

    constexpr uint64_t solelyFlag[] = {RT_EVENT_MC2, RT_EVENT_EXTERNAL};
    for (const uint64_t itemFlag : solelyFlag) {
        COND_RETURN_OUT_ERROR_MSG_CALL(
            (((flag & (itemFlag)) != 0UL) &&
            ((flag & (~itemFlag)) != 0UL)),
            RT_ERROR_INVALID_VALUE,
            "Invalid flag, current flag = %" PRIu64 ", "
            "the flag[%" PRIu64 "] does not support OR operations with other flags.",
            flag, itemFlag);
    }

    const rtError_t error = impl_->EventCreate(evt, flag);
    ERROR_RETURN(error, "Create event failed.");
    RT_LOG(RT_LOG_DEBUG, "event create success, flag = %" PRIu64 "", flag);
    return error;
}

rtError_t ApiErrorDecorator::EventCreateEx(Event ** const evt, const uint64_t flag)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    const rtChipType_t chipType = Runtime::Instance()->GetChipType();
    constexpr uint64_t solelyFlag[] = {RT_EVENT_MC2, RT_EVENT_EXTERNAL, RT_EVENT_IPC};
    for (const uint64_t itemFlag : solelyFlag) {
        COND_RETURN_OUT_ERROR_MSG_CALL(
            (((flag & (itemFlag)) != 0UL) &&
            ((flag & (~itemFlag)) != 0UL)),
            RT_ERROR_INVALID_VALUE,
            "Invalid flag, current flag = %" PRIu64 ", "
            "the flag[%" PRIu64 "] does not support OR operations with other flags.",
            flag, itemFlag);
    }
    if ((flag == RT_EVENT_IPC) && (!IS_SUPPORT_CHIP_FEATURE(chipType, RtOptionalFeatureType::RT_FEATURE_IPC_EVENT))) {
        RT_LOG(RT_LOG_WARNING, "chip type(%d) does not support ipc event.", static_cast<int32_t>(chipType));
        return RT_ERROR_FEATURE_NOT_SUPPORT;
    }
    constexpr uint32_t maxFlag = (RT_EVENT_DDSYNC_NS | RT_EVENT_STREAM_MARK | RT_EVENT_DDSYNC |
                                  RT_EVENT_TIME_LINE | RT_EVENT_IPC);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((flag & maxFlag) == 0U) || (flag > maxFlag), 
        RT_ERROR_INVALID_VALUE, flag, "(0, " + std::to_string(maxFlag) + "]");

    const rtError_t error = impl_->EventCreateEx(evt, flag);
    ERROR_RETURN(error, "Create event failed.");
    RT_LOG(RT_LOG_DEBUG, "event create success, flag = %" PRIu64 "", flag);
    return error;
}

rtError_t ApiErrorDecorator::EventDestroy(Event *evt)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    return impl_->EventDestroy(evt);
}

rtError_t ApiErrorDecorator::EventDestroySync(Event *evt)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventDestroySync api");
    return impl_->EventDestroySync(evt);
}

rtError_t ApiErrorDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    COND_RETURN_WARN(((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)) && (stm != nullptr) &&
        (stm->IsCapturing())), RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in capture stream flag");
    const rtError_t error = impl_->EventRecord(evt, stm);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_FEATURE_NOT_SUPPORT),
        error, "Record event failed.");
    return error;
}

rtError_t ApiErrorDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(evtId, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtGetEventID api");
    return impl_->GetEventID(evt, evtId);
}
