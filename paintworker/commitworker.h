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

#ifndef ANDROID_COMMIT_WORKER_H_
#define ANDROID_COMMIT_WORKER_H_

#include "worker.h"
#include <unistd.h>
#include <sys/mman.h>
#include <cutils/properties.h>
//open header
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
//map header
#include <map>
#include <time.h>
#include <ui/Region.h>
#include <utils/Log.h>
#include <utils/Timers.h>
#include <system/graphics.h>
#include "rkcfa_api.h"

using namespace android;

#define EINK_FB_SIZE		0x500000 /* 5M */

/*
* ebc buf format
*/
#define EBC_Y4 (0)
#define EBC_Y8 (1)

/*
 * ebc system ioctl command
 */
#define EBC_GET_BUFFER				(0x7000)
#define EBC_SEND_BUFFER			(0x7001)
#define EBC_GET_BUFFER_INFO		(0x7002)
#define EBC_SET_FULL_MODE_NUM	(0x7003)
#define EBC_ENABLE_OVERLAY		(0x7004)
#define EBC_DISABLE_OVERLAY		(0x7005)
#define EBC_GET_OSD_BUFFER		(0x7006)
#define EBC_SEND_OSD_BUFFER		(0x7007)
#define EBC_NEW_BUF_PREPARE		(0x7008)
#define EBC_SET_DIFF_PERCENT		(0x7009)
#define EBC_WAIT_NEW_BUF_TIME	(0x700a)
#define EBC_GET_OVERLAY_STATUS	(0x700b)
#define EBC_ENABLE_BG_CONTROL	(0x700c)
#define EBC_DISABLE_BG_CONTROL	(0x700d)
#define EBC_ENABLE_RESUME_COUNT	(0x700e)
#define EBC_DISABLE_RESUME_COUNT	(0x700f)
#define EBC_GET_BUF_FORMAT		(0x7010)
#define EBC_DROP_PREV_BUFFER		(0x7011)
#define EBC_GET_STATUS				(0x7012)
#define EBC_SET_FB_BLANK				(0x7013)
#define EBC_SET_FB_UNBLANK			(0x7014)
#define EBC_ENABLE_REPAIR			(0x7015)
#define EBC_DISABLE_REPAIR			(0x7016)
#define EBC_GET_OSD_RGBA		(0x7017)

/*
 * IMPORTANT: Those values is corresponding to android hardware program,
 * so *FORBID* to changes bellow values, unless you know what you're doing.
 * And if you want to add new refresh modes, please appended to the tail.
 */
enum panel_refresh_mode {
    EPD_AUTO		= 0,
    EPD_OVERLAY		= 1,
    EPD_FULL_GC16		= 2,
    EPD_FULL_GL16		= 3,
    EPD_FULL_GLR16		= 4,
    EPD_FULL_GLD16		= 5,
    EPD_FULL_GCC16		= 6,
    EPD_PART_GC16		= 7,
    EPD_PART_GL16		= 8,
    EPD_PART_GLR16		= 9,
    EPD_PART_GLD16		= 10,
    EPD_PART_GCC16		= 11,
    EPD_A2			= 12,
    EPD_DU			= 13,
    EPD_DU4			= 14,
    EPD_A2_ENTER	= 15,
    EPD_RESET		= 16,
};

/*
 * IMPORTANT: android hardware use struct, so *FORBID* to changes this, unless you know what you're doing.
 */
struct ebc_buf_info_t {
    int offset;
    int epd_mode;
    int height;
    int width;
    int panel_color;
    int win_x1;
    int win_y1;
    int win_x2;
    int win_y2;
    int width_mm;
    int height_mm;
    int dropable;
    char tid_name[16];
    int dma_buf_fd;
};

struct win_coordinate {
    int left;
    int top;
    int right;
    int bottom;
};

class CommitWorker : public Worker
{
public:
    CommitWorker();
    ~CommitWorker() override;
    int Init();
    void set_path_buffer(void *path_buffer);
    void set_win_info(int x, int y);
    void set_point_info(int x, int y);
    void set_first_win_info();
    void init_draw_win_info(int x1, int y1, int x2, int y2);
    void setPenWidth(int width);
    void setPenColor(unsigned char a, unsigned char r, unsigned char g, unsigned char b);
    void drawBuf(void);
    void clearScreen();
    void dump(const char *data_type, void *buffer, int width, int height, int size);
    void setOverlayEnable(bool isOverlayEnable);
    void setIsSendBuffer(bool isSendBuffer);
    void setIsSyncBitmap(bool isSyncBitmap);
    int rgba8888_to_color_eink(Rect *rect);
    int set_color_buffer(void);
protected:
    void Routine() override;

private:
    void onFirstRef();
    void *ebc_buffer_base = NULL;
    int ebc_buf_format = EBC_Y4;
    struct ebc_buf_info_t ebc_buf_info;
    win_coordinate win_info;
    int last_x = 0;
    int last_y = 0;
    bool update_enable = false;
    int pen_width;
    unsigned int pen_color = 0x00ffffff;
    unsigned char pen_gray = 0xff;
    int ebc_fd = -1;
    void *rgba_buffer;
    int rgba_fd;
    int *gray16_buffer;
    int gray16_fd = 0;
    void *color_buffer;
    void *rgba_buffer_copy;
    int pattern_width = 1;
    int pattern_height = 1;
    int roi_width;
    int roi_height;

    rkcfa_proc_params rkcfa_para;
    rkcfa_context rkcfa_ctx = 0;
};
#endif
