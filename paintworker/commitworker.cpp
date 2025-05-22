/*
 * Copyright (C) 2018 Fuzhou Rockchip Electronics Co.Ltd.
 *
 * Modification based on code covered by the Apache License, Version 2.0 (the "License").
 * You may not use this software except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS TO YOU ON AN "AS IS" BASIS
 * AND ANY AND ALL WARRANTIES AND REPRESENTATIONS WITH RESPECT TO SUCH SOFTWARE, WHETHER EXPRESS,
 * IMPLIED, STATUTORY OR OTHERWISE, INCLUDING WITHOUT LIMITATION, ANY IMPLIED WARRANTIES OF TITLE,
 * NON-INFRINGEMENT, MERCHANTABILITY, SATISFACTROY QUALITY, ACCURACY OR FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.
 *
 * IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
 * GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Copyright (C) 2015 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <commitworker.h>
#include <paintworker.h>

using namespace android;

//static pthread_mutex_t win_info_lock;
static bool mIsSendBuffer = false;
static bool mIsSyncBitmap = false;

int CommitWorker::rgba8888_to_color_eink(Rect *rect)
{
    int width = ebc_buf_info.width;
    int height = ebc_buf_info.height;
    int index, map_index;
    struct buffer_record{
        unsigned int rgba;
        unsigned char y;
    };
    vector<buffer_record>old_buffer;
    bool color_find = false;

    for (int j = rect->top; j < rect->bottom; j++) {
        for (int i = rect->left; i < rect->right; i++) {
            index = i + j * width;
            if (roi_width == width && roi_height == height)
                map_index = index;
            else
                map_index = (i % roi_width) + (j % roi_height) * width;
            // if ((((unsigned int *)rgba_buffer)[index] & 0xff000000) < 0x7f000000)
            if ((((unsigned int *)rgba_buffer)[index] & 0xff000000) < 0x9f000000)
                continue;
            if (((unsigned int *)rgba_buffer)[index] == ((unsigned int *)rgba_buffer_copy)[index])
                continue;
            ((unsigned char *)gray16_buffer)[index] = ((unsigned char *)color_buffer)[map_index];
            ((unsigned int *)rgba_buffer_copy)[index] = ((unsigned int *)rgba_buffer)[index];
        }
    }
    dump("rgba", rgba_buffer, width, height, width * height * 4);
    dump("gray", gray16_buffer, width, height, width * height);

    return 0;
}

int CommitWorker::set_color_buffer(void)
{
    int ret = 0;
    unsigned char *rgba_temp;
    int width = ebc_buf_info.width;
    int height = ebc_buf_info.height;
    char default_value[PROPERTY_VALUE_MAX];
    char value[PROPERTY_VALUE_MAX];

    switch (rkcfa_para.ePlatform) {
    case RKCFA_PLAT_EC060KC1:
    case RKCFA_PLAT_EC070KC1:
    case RKCFA_PLAT_EC078KH6:
    case RKCFA_PLAT_EC103KH3:
        pattern_width = 3;
        pattern_height = 3;
        break;
    case RKCFA_PLAT_EC060KH3:
    case RKCFA_PLAT_EC060KH4:
    case RKCFA_PLAT_EC078KH3:
        pattern_width = 2;
        pattern_height = 6;
        break;
    case RKCFA_PLAT_OPM103E5:
    case RKCFA_PLAT_OPM133C1:
        pattern_width = 2;
        pattern_height = 2;
        break;
    default:
        pattern_width = 1;
        pattern_height = 1;
        break;
    }

    snprintf(default_value, sizeof(default_value), "%d", width);
    property_get("sys.ebook.roi_width", value, default_value);
    roi_width = atoi(value);
    roi_width = roi_width == width ? roi_width : roi_width / pattern_width * pattern_width;
    snprintf(default_value, sizeof(default_value), "%d", height);
    property_get("sys.ebook.roi_height", value, default_value);
    roi_height = atoi(value);
    roi_height = roi_height == height ? roi_height : roi_height / pattern_height * pattern_height;
    // ALOGD("%s: roi_width=%d, roi_height=%d", __FUNCTION__, roi_width, roi_height);

	if (ebc_buf_info.panel_color)
        rgba_temp = (unsigned char *)malloc(width * height * 4);
    else
        rgba_temp = (unsigned char *)malloc(width * height * 1);

    rkcfa_para.pSrcBuffer = (unsigned char *)rgba_temp;
    rkcfa_para.pDstBuffer = (unsigned char *)color_buffer;
    rkcfa_para.eAlgoType = RKCFA_TYPE_A2;  // CFA algorithm type
    rkcfa_para.nA2CompLevel = 0;
    rkcfa_para.nA2AlgoType = 1;
    rkcfa_para.bForceRunWithCpu = 1;
    rkcfa_para.sRoiInfo.bEnableRoi = 1;
    rkcfa_para.sRoiInfo.x = 0;
    rkcfa_para.sRoiInfo.y = 0;
    rkcfa_para.sRoiInfo.w = roi_width;
    rkcfa_para.sRoiInfo.h = roi_height;

    for (int h = 0; h < roi_height; h++) {
        for (int w = 0; w < roi_width; w++) {
            if (ebc_buf_info.panel_color)
                ((unsigned int *)rgba_temp)[w + h * width] = pen_color;
            else
                rgba_temp[w + h * width] = pen_gray;
        }
    }
    ret = rkcfa_proc(rkcfa_ctx, &rkcfa_para);
    if (ret) {
        ALOGE("%s: rkcfa_proc failed!!!!", __FUNCTION__);
        goto err;
    }
    dump("rgba_roi", rgba_temp, width, height, width * height * 4);
    dump("gray_roi", color_buffer, width, height, width * height);

    for (int h = 0; h < roi_height; h++) {
        for (int w = 0; w < roi_width; w++) {
            if (((unsigned char *)color_buffer)[w + h * width] == 0xf0)
                ((unsigned char *)color_buffer)[w + h * width] = 0xe0;
        }
    }

err:
    free(rgba_temp);
    return ret;
}

CommitWorker::CommitWorker()
    : Worker("CommitWorker", HAL_PRIORITY_URGENT_DISPLAY)
{
    fprintf(stderr, "new CommitWorker\n");

}

CommitWorker::~CommitWorker()
{
    ALOGE("~CommitWorker");
    fprintf(stderr, "~CommitWorker() \n");
    //apk完全退出时，可能需要销毁
    setOverlayEnable(false);
    if (ebc_fd > 0) {
        close(ebc_fd);
    }
    if (ebc_buffer_base != NULL) {
        munmap(ebc_buffer_base, EINK_FB_SIZE * 9);
        ebc_buffer_base = NULL;
    }
    if (rgba_buffer != NULL) {
        rgba_buffer = NULL;
    }
    if (rgba_buffer_copy != NULL) {
        free(rgba_buffer_copy);
        rgba_buffer_copy = NULL;
    }
    if (color_buffer != NULL) {
        free(color_buffer);
        color_buffer = NULL;
    }
    rkcfa_deinit(rkcfa_ctx);
}

int CommitWorker::Init()
{
    struct ebc_buf_info_t buf_info;

    ebc_fd = open("/dev/ebc", O_RDWR, 0);
    if (ebc_fd < 0) {
        ALOGE("open /dev/ebc failed\n");
    }

    if (ioctl(ebc_fd, EBC_GET_BUFFER_INFO, &ebc_buf_info) != 0) {
        ALOGE("GET_EBC_BUFFER failed\n");
    }

    if (ioctl(ebc_fd, EBC_GET_BUF_FORMAT, &ebc_buf_format) != 0){
        ALOGE("EBC_GET_BUF_FORMAT failed\n");
    }

    ebc_buffer_base = mmap(0, EINK_FB_SIZE * 9, PROT_READ | PROT_WRITE, MAP_SHARED, ebc_fd, 0);
    if (ebc_buffer_base == MAP_FAILED) {
        ALOGE("Error mapping the ebc buffer (%s)\n", strerror(errno));
    }

    unsigned long vaddr_real = intptr_t(ebc_buffer_base);
    if (ioctl(ebc_fd, EBC_GET_OSD_BUFFER, &buf_info) != 0) {
        ALOGE("EBC_GET_OSD_BUFFER failed\n");
    }
    gray16_buffer = (int *)(vaddr_real + buf_info.offset);
    if (ebc_buf_format == EBC_Y4)
        memset(gray16_buffer, 0xff, ebc_buf_info.width * ebc_buf_info.height >> 1);
    else
        memset(gray16_buffer, 0xf0, ebc_buf_info.width * ebc_buf_info.height);
    ALOGD("width:%d,height:%d", ebc_buf_info.width, ebc_buf_info.height);
    setOverlayEnable(true);

    rgba_buffer_copy = malloc(ebc_buf_info.width * ebc_buf_info.height * 4);
    color_buffer = malloc(ebc_buf_info.width * ebc_buf_info.height);

    //pthread_mutex_init(&win_info_lock, NULL);

	//init rkcfa
	int ret = rkcfa_init(&rkcfa_ctx);
	if (ret) {
		ALOGE("rkcfa_init error, ret = %d\n", ret);
		return -1;
	}

	memset(&rkcfa_para, 0, sizeof(rkcfa_para));
	ret = rkcfa_reset_params(&rkcfa_para);
	if (ret) {
		ALOGE("rkcfa_reset_params error, ret = %d\n", ret);
		return -1;
	}

	if (ebc_buf_info.panel_color) {
		rkcfa_para.ePlatform = (rkcfa_platform)ebc_buf_info.panel_color;  // target hardware platform
		rkcfa_para.eAlgoType = RKCFA_TYPE_DEFAULT;  // CFA algorithm type
		rkcfa_para.eImgFormat = RKCFA_FMT_RGBA8888;  // input image format, one of the RGB family
		rkcfa_para.nImgWid = ebc_buf_info.width;  // unit: pixel
		rkcfa_para.nImgHgt = ebc_buf_info.height;  // unit: pixel
		rkcfa_para.nSrcWidStride = ebc_buf_info.width * 4;  // unit: byte,  x4 for RGBA8888 buffer
		rkcfa_para.nSrcHgtStride = ebc_buf_info.height;  // unit: pixel, no padding on the input buffer in this case
		rkcfa_para.nDstWidStride = ebc_buf_info.width * 1;  // unit: byte,  x1 for gray buffer
		rkcfa_para.nDstHgtStride = ebc_buf_info.height;  // unit: pixel, no padding on the output buffer in this case
		rkcfa_para.bDither = 0;  // with dither ON or OFF
		rkcfa_para.nColorDepth = 64;  // color depth,     range: [0, 128], default: 64
		rkcfa_para.nContrastGain = 64;  // contrast gain,   range: [0, 128], default: 64
		rkcfa_para.nSaturationGain = 64;  // saturation gain, range: [0, 128], default: 64
		rkcfa_para.nLuminanceGain = 64;  // luminance gain,  range: [0, 128], default: 64
		rkcfa_para.nSharpenGain = 64; // sharpen gain,  range: [0, 128], default: 64
        rkcfa_para.bForceRunWithCpu = 1;
	} else {
		rkcfa_para.ePlatform = RKCFA_PLAT_COMMON;  // target hardware platform
		rkcfa_para.eAlgoType = RKCFA_TYPE_A2;  // CFA algorithm type
		rkcfa_para.eImgFormat = RKCFA_FMT_GRAY;  // input image format, one of the RGB family
		rkcfa_para.nImgWid = ebc_buf_info.width;  // unit: pixel
		rkcfa_para.nImgHgt = ebc_buf_info.height;  // unit: pixel
		rkcfa_para.nSrcWidStride = ebc_buf_info.width * 1;  // unit: byte,  x4 for RGBA8888 buffer
		rkcfa_para.nSrcHgtStride = ebc_buf_info.height;  // unit: pixel, no padding on the input buffer in this case
		rkcfa_para.nDstWidStride = ebc_buf_info.width * 1;  // unit: byte,  x1 for gray buffer
		rkcfa_para.nDstHgtStride = ebc_buf_info.height;  // unit: pixel, no padding on the output buffer in this case
		rkcfa_para.bDither = 0;  // with dither ON or OFF
		rkcfa_para.nColorDepth = 64;  // color depth,     range: [0, 128], default: 64
		rkcfa_para.nContrastGain = 64;  // contrast gain,   range: [0, 128], default: 64
		rkcfa_para.nSaturationGain = 64;  // saturation gain, range: [0, 128], default: 64
		rkcfa_para.nLuminanceGain = 64;  // luminance gain,  range: [0, 128], default: 64
		rkcfa_para.nSharpenGain = 64; // sharpen gain,  range: [0, 128], default: 64
        rkcfa_para.bForceRunWithCpu = 1;
	}

    update_enable = false;
    return InitWorker();
}

void CommitWorker::set_path_buffer(void *path_buffer)
{
    rgba_buffer = path_buffer;
}

void CommitWorker::setPenWidth(int width)
{
    pen_width = width + 10;
}

void CommitWorker::setPenColor(unsigned char a, unsigned char r, unsigned char g, unsigned char b)
{
    pen_color = 0;
    pen_color |= ((unsigned int)a << 24);
    pen_color |= ((unsigned int)b << 16);
    pen_color |= ((unsigned int)g << 8);
    pen_color |= ((unsigned int)r << 0);
    pen_gray = (r * 299 + g * 587 + b * 114) / 1000;
    set_color_buffer();
}

void CommitWorker::set_point_info(int x, int y)
{
    //pthread_mutex_lock(&win_info_lock);
    last_x = x;
    last_y = y;
    //update_enable = true;
    win_info.left = x;
    win_info.right = x;
    win_info.top = y;
    win_info.bottom = y;
    //pthread_mutex_unlock(&win_info_lock);
}

void CommitWorker::set_win_info(int x, int y)
{
    //pthread_mutex_lock(&win_info_lock);
    last_x = x;
    last_y = y;
    //update_enable = true;
    if(win_info.left > x)
        win_info.left = x;
    if(win_info.right < x)
        win_info.right = x;
    if(win_info.top > y)
        win_info.top = y;
    if(win_info.bottom < y)
        win_info.bottom = y;
    //pthread_mutex_unlock(&win_info_lock);
}

void CommitWorker::set_first_win_info()
{
    win_info.left = last_x;
    win_info.right = last_x;
    win_info.top = last_y;
    win_info.bottom = last_y;
    //update_enable = false;
}

void CommitWorker::init_draw_win_info(int x1, int y1, int x2, int y2)
{
    ALOGE("Flash test : +++++++++++++ native_init() read init_draw_win_info(%d, %d, %d, %d)\n", x1, y1, x2, y2);
    //pthread_mutex_lock(&win_info_lock);
    win_info.left = x1;
    win_info.right = x2;
    win_info.top = y1;
    win_info.bottom = y2;
    //pthread_mutex_unlock(&win_info_lock);
}

void CommitWorker::drawBuf(void)
{
        struct ebc_buf_info_t buf_info;

        buf_info.win_x1 = win_info.left - pen_width >= 0 ? win_info.left - pen_width : 0;
        buf_info.win_y1 = win_info.top - pen_width >= 0 ? win_info.top - pen_width : 0;
        buf_info.win_x2 = win_info.right + pen_width <= ebc_buf_info.width ? win_info.right + pen_width : ebc_buf_info.width;
        buf_info.win_y2 = win_info.bottom + pen_width <= ebc_buf_info.height ? win_info.bottom + pen_width : ebc_buf_info.height;
        set_first_win_info();
        unsigned long vaddr_real = intptr_t(ebc_buffer_base);

        Rect rect = Rect(buf_info.win_x1, buf_info.win_y1, buf_info.win_x2, buf_info.win_y2);
        Region region = Region(rect);
        buf_info.epd_mode = EPD_OVERLAY;

        nsecs_t start = systemTime(SYSTEM_TIME_MONOTONIC);
        rgba8888_to_color_eink(&rect);
        nsecs_t end = systemTime(SYSTEM_TIME_MONOTONIC);
        if (((end - start) * 0.000001f) > 2) {
            ALOGD("---zc latency test:buf transfer,time=%0.3fms\n", (end - start) * 0.000001f);
        }

        if(ioctl(ebc_fd, EBC_SEND_OSD_BUFFER,&buf_info) != 0) {
            fprintf(stderr,"SET_EBC_SEND_BUFFER failed\n");
            return;
        }
        return;

}

void CommitWorker::Routine()
{
    int ret = Lock();
    if (ret) {
        ALOGE("Failed to lock worker, %d", ret);
        return;
    }

    int wait_ret = 0;
    if (rgba_buffer != NULL && ebc_buffer_base != NULL) {
        if(update_enable == false)
            wait_ret = WaitForSignalOrExitLocked();

        ret = Unlock();
        if (ret) {
            ALOGE("Failed to lock worker, %d", ret);
            return;
        }

        struct ebc_buf_info_t buf_info;
        //pthread_mutex_lock(&win_info_lock);
        buf_info.win_x1 = win_info.left - pen_width >= 0 ? win_info.left - pen_width : 0;
        buf_info.win_y1 = win_info.top - pen_width >= 0 ? win_info.top - pen_width : 0;
        buf_info.win_x2 = win_info.right + pen_width <= ebc_buf_info.width ? win_info.right + pen_width : ebc_buf_info.width;
        buf_info.win_y2 = win_info.bottom + pen_width <= ebc_buf_info.height ? win_info.bottom + pen_width : ebc_buf_info.height;
        set_first_win_info();
        //pthread_mutex_unlock(&win_info_lock);
        unsigned long vaddr_real = intptr_t(ebc_buffer_base);

        Rect rect = Rect(buf_info.win_x1, buf_info.win_y1, buf_info.win_x2, buf_info.win_y2);
        Region region = Region(rect);
        buf_info.epd_mode = EPD_OVERLAY;

        nsecs_t start = systemTime(SYSTEM_TIME_MONOTONIC);
        rgba8888_to_color_eink(&rect);
        /*nsecs_t end = systemTime(SYSTEM_TIME_MONOTONIC);
        if (((end - start) * 0.000001f) > 2) {
            ALOGD("latency test:buf transfer,time=%0.3fms\n", (end - start) * 0.000001f);
        }*/

        if(ioctl(ebc_fd, EBC_SEND_OSD_BUFFER,&buf_info)!=0) {
            fprintf(stderr,"SET_EBC_SEND_BUFFER failed\n");
            return;
        }
        return;
    } else {
        int ret = Unlock();
        if (ret) {
            ALOGE("Failed to lock worker, %d", ret);
            return;
        }
        return;
    }
}

void CommitWorker::clearScreen()
{
    ALOGD("clearScreen");

    for (int i = 0; i < ebc_buf_info.height * ebc_buf_info.width; i++)
        ((unsigned int *)rgba_buffer)[i] = 0x00ffffff;
    memcpy(rgba_buffer_copy, rgba_buffer, ebc_buf_info.height * ebc_buf_info.width * 4);

    if (ebc_buf_format == EBC_Y4)
        memset(gray16_buffer, 0xff, ebc_buf_info.width * ebc_buf_info.height >> 1);
    else
        memset(gray16_buffer, 0xf0, ebc_buf_info.width * ebc_buf_info.height);

    struct ebc_buf_info_t buf_info;

    unsigned long vaddr_real = intptr_t(ebc_buffer_base);
    buf_info.win_x1 = 0;
    buf_info.win_y1 = 0;
    buf_info.win_y2 = ebc_buf_info.height;
    buf_info.win_x2 = ebc_buf_info.width;
    buf_info.epd_mode = EPD_OVERLAY;

    if (ioctl(ebc_fd, EBC_SEND_OSD_BUFFER, &buf_info) != 0) {
        fprintf(stderr,"SET_EBC_SEND_BUFFER failed\n");
        return;
    }

}

void CommitWorker::dump(const char *data_type, void *buffer, int width, int height, int size)
{
    // ALOGD("dump");
    char value[PROPERTY_VALUE_MAX];
    char data_name[128];
    static int DumpSurfaceCount = 0;

    property_get("sys.note.dump", value, "0");
    if (atoi(value)) {
        sprintf(data_name, "/data/dump/%s_%d_%d_%d.bin", data_type, width, height, DumpSurfaceCount);
        // sprintf(data_name, "/data/dump/%s_%d_%d.bin", data_type, width, height);
        FILE *file = fopen(data_name, "wb");
        if(NULL == buffer) {
            ALOGD("NULL == buffer");
            return;
        }
        if (file) {
            fwrite(buffer, size, 1, file);
            fflush(file);
            fclose(file);
        }
	    DumpSurfaceCount++;
    }
}

void CommitWorker::setOverlayEnable(bool isOverlayEnable)
{
    // return;
    if(isOverlayEnable) {
        if(ioctl(ebc_fd, EBC_ENABLE_OVERLAY, NULL) != 0) {
            ALOGE("setOverlayEnable true failed\n");
        } else {
            ALOGI("setOverlayEnable true success\n");
        }
    } else {
        if(ioctl(ebc_fd, EBC_DISABLE_OVERLAY, NULL) != 0) {
            ALOGE("setOverlayEnable false failed\n");
        } else {
            ALOGI("setOverlayEnable false success\n");
        }
    }
}

void CommitWorker::setIsSendBuffer(bool isSendBuffer)
{
    mIsSendBuffer = isSendBuffer;
}

void CommitWorker::setIsSyncBitmap(bool isSyncBitmap)
{
    mIsSyncBitmap = isSyncBitmap;
}
