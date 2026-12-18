# 5.3.0 the Vulkan check the app makes before it loads the game (vkprobe.c). Plain C, nothing but the system linked.
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := vkprobe
LOCAL_SRC_FILES := vkprobe.c
LOCAL_CFLAGS := -O2
LOCAL_LDLIBS := -ldl
include $(BUILD_SHARED_LIBRARY)
