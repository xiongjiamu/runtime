# api_error_aclgraph.cc 修改点汇总表格

| 序号 | 函数名 | 修改前代码 | 修改措施 | 更新后代码 |
|------|--------|-----------|---------|-----------|
| 1 | StreamBeginCapture | `COND_RETURN_ERROR_MSG_INNER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, "stream flag does not support capture to model, flag=%u.", stm->Flags());` | 替换为 EE1011 宏，使用 StreamFlagsToString 格式化 flag | `COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, StreamFlagsToString(stm->Flags()), "stream flag", "Stream " + std::to_string(stm->Id_()) + " does not support the ACL Graph");` |
| 2 | StreamEndCapture | `COND_RETURN_ERROR_MSG_INNER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, "stream flag does not support capture to model, flag=%u.", stm->Flags());` | 替换为 EE1011 宏，使用 StreamFlagsToString 格式化 flag | `COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, StreamFlagsToString(stm->Flags()), "stream flag", "Stream " + std::to_string(stm->Id_()) + " does not support the ACL Graph");` |
| 3 | StreamBeginTaskUpdate | `COND_RETURN_ERROR_MSG_INNER(stm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "the stream is capturing.");` | 替换为 EE1006 宏，上报 stream 处于 capture 阶段 | `COND_RETURN_AND_MSG_OUTER(stm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |
| 4 | StreamEndTaskUpdate | `COND_RETURN_ERROR_MSG_INNER(stm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "the stream is capturing.");` | 替换为 EE1006 宏，上报 stream 处于 capture 阶段 | `COND_RETURN_AND_MSG_OUTER(stm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |
| 5 | StreamAddToModel | `COND_RETURN_ERROR_MSG_INNER(captureMdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "model does not support stream to model, modelType=%d .", captureMdl->GetModelType());` | 替换为 EE1006 宏，上报 model 类型不支持 | `COND_RETURN_AND_MSG_OUTER(captureMdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "non aclGraph mode");` |
| 6 | StreamAddToModel | `COND_RETURN_ERROR_MSG_INNER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, "stream flag does not support capture to model, flag=%u.", stm->Flags());` | 替换为 EE1011 宏，使用 StreamFlagsToString 格式化 flag | `COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, StreamFlagsToString(stm->Flags()), "stream flag", "Stream " + std::to_string(stm->Id_()) + " does not support the ACL Graph");` |
| 7 | StreamBeginTaskGrp | `COND_RETURN_ERROR_MSG_INNER(!stm->IsCapturing(), RT_ERROR_STREAM_NOT_CAPTURED, "the stream is not captured.");` | 替换为 EE1006 宏，上报 stream 不在 capture 阶段 | `COND_RETURN_AND_MSG_OUTER(!stm->IsCapturing(), RT_ERROR_STREAM_NOT_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " is not in the capture stage");` |
| 8 | StreamEndTaskGrp | `COND_RETURN_ERROR_MSG_INNER(!stm->IsCapturing(), RT_ERROR_STREAM_NOT_CAPTURED, "the stream is not captured.");` | 替换为 EE1006 宏，上报 stream 不在 capture 阶段 | `COND_RETURN_AND_MSG_OUTER(!stm->IsCapturing(), RT_ERROR_STREAM_NOT_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " is not in the capture stage");` |

---

## 修改统计

- **EE1011 stream flag 不支持 ACL Graph**: 3处
- **EE1006 capture 阶段状态校验**: 5处

**总计**: 8个修改点