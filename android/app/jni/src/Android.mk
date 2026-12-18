# The game itself: one translation unit (src/game.cpp includes the headers), the same source as the desktop builds.
# __ANDROID__ selects OpenGL ES 3.0, the touch controls, phone-sized render targets and the app's private storage.
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := main

SDL_PATH := ../SDL
GAME_SRC := ../../../../src

LOCAL_C_INCLUDES := $(LOCAL_PATH)/$(SDL_PATH)/include $(LOCAL_PATH)/$(GAME_SRC)

LOCAL_SRC_FILES := $(GAME_SRC)/game.cpp

LOCAL_CPPFLAGS := -std=c++17 -O2 -DFCF_GLES -Wno-unused-function
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -lGLESv3 -llog -landroid

include $(BUILD_SHARED_LIBRARY)

# 5.3.0 the same game with the Vulkan renderer (src/gfx_vk.h), loaded instead of libmain.so where the phone's Vulkan
# driver can run it (FogCityFuryActivity asks libvkprobe.so first). Vulkan is loaded at run time through SDL: nothing
# more is linked. No ray tracing here (no FCF_RT).
include $(CLEAR_VARS)

LOCAL_MODULE := main_vk

LOCAL_C_INCLUDES := $(LOCAL_PATH)/$(SDL_PATH)/include $(LOCAL_PATH)/$(GAME_SRC)

LOCAL_SRC_FILES := $(GAME_SRC)/game.cpp

LOCAL_CPPFLAGS := -std=c++17 -O2 -DFCF_GFX_VK -Wno-unused-function
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -llog -landroid -ldl

include $(BUILD_SHARED_LIBRARY)
