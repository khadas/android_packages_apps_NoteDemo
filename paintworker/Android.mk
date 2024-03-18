LOCAL_PATH:= $(call my-dir)
include $(CLEAR_VARS)
uses-permission android:name="android.permission.ACCESS_SURFACE_FLINGER"
LOCAL_SRC_FILES:= \
	wenote_jni.cpp \
	getevent.cpp \
	commitworker.cpp \
	paintworker.cpp \
	main.cpp \
	worker.cpp

#rgb888_to_gray_256_neon.s \

LOCAL_SHARED_LIBRARIES := \
	libjpeg \
	libpng \
	libcutils \
	libandroidfw \
	libutils \
	libbinder \
	libui \
	libskia \
	libgui \
	liblog

LOCAL_C_INCLUDES := \
	system/core/include/utils \
	frameworks/base/core/jni/include \
	external/skia/src/core/ \
	external/libjpeg-turbo \
	external/libpng

# rotation defined from Board config
ifeq ($(SF_PRIMARY_DISPLAY_ORIENTATION), 90)
LOCAL_CPPFLAGS += -DROTATION=90
else ifeq ($(SF_PRIMARY_DISPLAY_ORIENTATION), 180)
LOCAL_CPPFLAGS += -DROTATION=180
else ifeq ($(SF_PRIMARY_DISPLAY_ORIENTATION), 270)
LOCAL_CPPFLAGS += -DROTATION=270
else
LOCAL_CPPFLAGS += -DROTATION=0
endif

ifeq ($(HAVE_PEN_DEVICE), true)
LOCAL_CPPFLAGS += -DXSCALE=$(PEN_XSCALE)
LOCAL_CPPFLAGS += -DYSCALE=$(PEN_YSCALE)
else
LOCAL_CPPFLAGS += -DXSCALE=1
LOCAL_CPPFLAGS += -DYSCALE=1
endif

LOCAL_CFLAGS := -O2 -g -W -Wall -Wno-unused-parameter -Wno-unused-variable -Wno-constant-conversion -Wno-sign-compare
LOCAL_LDLIBS := -ljnigraphics

LOCAL_MODULE:= libpaintworker

LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)
