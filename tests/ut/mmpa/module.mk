
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := libmmpa_utest
LOCAL_CLASSFILE_RULE := mmpa

LOCAL_CFLAGS += -DOS_TYPE=0

LOCAL_SRC_FILES :=  \
    test/mmpa_linux_unittest.cc \
    stub/mmpa_linux_stubtest.cc \
    ../../../../../abl/mmpa/src/mmpa_linux.c \
    ../../../../../abl/mmpa/src/mmpa_linux_thread.c \
    ../../../../../abl/mmpa/src/mmpa_linux_file.c \
    ../../../../../abl/mmpa/src/mmpa_linux_time.c \
    ../../../../../abl/mmpa/src/mmpa_linux_atom.c \
    ../../../../../abl/mmpa/src/mmpa_linux_dlfcn.c \
    ../../../../../abl/mmpa/src/mmpa_linux_memory.c \
    ../../../../../abl/mmpa/src/mmpa_linux_message.c \
    ../../../../../abl/mmpa/src/mmpa_linux_option.c \
    ../../../../../abl/mmpa/src/mmpa_linux_env.c

LOCAL_C_INCLUDES := \
    $(TOPDIR)inc/mmpa \
    $(TOPDIR)abl/libc_sec/include

LOCAL_SHARED_LIBRARIES:= libc_sec

LOCAL_LDFLAGS := -ldl -lrt

include $(BUILD_UT_TEST)
