include_guard(GLOBAL)

set(RUNTIME_SNAPSHOT_API_SRC_FILES
    ${RUNTIME_SNAPSHOT_DIR}/api_c_snapshot.cc
)

set(RUNTIME_SNAPSHOT_COMMON_SRC_FILES
    ${RUNTIME_SNAPSHOT_DIR}/api_impl_snapshot.cc
    ${RUNTIME_SNAPSHOT_DIR}/api_impl_msg_snapshot.cc
    ${RUNTIME_SNAPSHOT_DIR}/context_snapshot.cc
    ${RUNTIME_SNAPSHOT_DIR}/device_error_snapshot.cc
    ${RUNTIME_SNAPSHOT_DIR}/device_msg_snapshot.cc
    ${RUNTIME_SNAPSHOT_DIR}/runtime_snapshot.cc
    ${RUNTIME_SNAPSHOT_DIR}/device_snapshot.cc
)
