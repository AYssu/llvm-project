LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := test_obfuscator
LOCAL_SRC_FILES := main.cpp
# OLLVM_FLAGS := -mllvm -irobf -mllvm -fla -mllvm -sobf -mllvm -sub -mllvm -sub_loop=2 -mllvm -icall -mllvm -ibr -mllvm -igv
# 开启 sobf 调试日志
SOBF_DEBUG_FLAGS := -mllvm -sobf-debug
OLLVM_FLAGS := -mllvm -sobf $(SOBF_DEBUG_FLAGS)

LOCAL_CFLAGS := $(OLLVM_FLAGS)
LOCAL_CPPFLAGS := -std=c++17 $(OLLVM_FLAGS)
LOCAL_LDFLAGS := -fPIE -pie

include $(BUILD_EXECUTABLE)
