LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_CFLAGS += -DMZ_ZIP_NO_CRYPTO
LOCAL_CFLAGS += -DZLIB_COMPAT
LOCAL_CFLAGS += -DHAVE_ZLIB

LOCAL_CPP_FEATURES += exceptions
LOCAL_MODULE    := mytool
LOCAL_SRC_FILES := \
src/main.cpp \
minizip/mz_strm.c\
minizip/mz_strm_buf.c \
minizip/mz_strm_mem.c \
minizip/mz_zip.c \
minizip/mz_zip_rw.c \
minizip/mz_crypt.c \
minizip/mz_strm_os_posix.c \
minizip/mz_os.c \
minizip/mz_os_posix.c \
minizip/mz_strm_split.c \
minizip/mz_strm_zlib.c \
jitana/util/axml_parser.cpp \
tinyxml/tinyxml2.cpp \

LOCAL_C_INCLUDES := \
$(LOCAL_PATH)/minizip \
$(LOCAL_PATH)/src \
$(LOCAL_PATH)/jitana/util \
$(LOCAL_PATH)/tinyxml \

LOCAL_LDLIBS := -lz
LOCAL_MODULE_CLASS := EXECUTABLES
LOCAL_MODULE_PATH := $(LOCAL_PATH)/bin

include $(BUILD_EXECUTABLE)
