LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

MOD_VERSION := $(strip $(file <$(LOCAL_PATH)/version.txt))

LOCAL_CPPFLAGS += -DMOD_VERSION=$(MOD_VERSION)

LOCAL_CPP_EXTENSION := .cpp .cc

ifeq ($(TARGET_ARCH_ABI), armeabi-v7a)
    LOCAL_MODULE := MenuSZK_v2
else
    LOCAL_MODULE := MenuSZK_v2_64
    LOCAL_CXXFLAGS += -DAML64
endif

rwildcard = $(foreach d,$(wildcard $(1)/*),$(call rwildcard,$(d),$(2)) $(filter $(subst *,%,$(2)),$(d)))

# src/ (recursivo) + aml/mod/ + include/json/ (recursivo)
LOCAL_SRC_FILES := $(patsubst $(LOCAL_PATH)/%,%, \
    $(call rwildcard,$(LOCAL_PATH)/src,*.cpp) \
    $(wildcard $(LOCAL_PATH)/aml/mod/*.cpp) \
    $(call rwildcard,$(LOCAL_PATH)/include/json,*.cpp) \
)

LOCAL_C_INCLUDES += $(LOCAL_PATH) $(LOCAL_PATH)/include $(LOCAL_PATH)/aml

# $(info ==================== SOURCE FILES ====================)
# $(foreach file,$(LOCAL_SRC_FILES),$(info $(file)))
# $(info ======================================================)

LOCAL_CXXFLAGS += -O2 -DNDEBUG -std=c++17

LOCAL_LDLIBS += -llog

LOCAL_CPPFLAGS += -DOBFUSCATION_KEY=\"$(OBFUSCATION_KEY)\"
# LOCAL_CPPFLAGS += -DOBFUSCATION_KEY=\"$(OBFUSCATION_KEY)\"

include $(BUILD_SHARED_LIBRARY)