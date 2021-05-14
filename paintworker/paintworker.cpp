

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

#include <paintworker.h>
#include <unistd.h>
#include <sys/mman.h>
#include <cutils/properties.h>
#include <linux/input.h>
#include "getevent.h"
#include "wenote_jni.h"
#include "common.h"
//open header
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
//map header
#include <map>
#include <math.h>
#include <time.h>
#include <utils/Log.h>
#include <utils/Timers.h>
#include <cstdlib>

using namespace android;
using namespace std;
#include <vector>
#include <list>

static unsigned int  x     = 0;
static unsigned int  y     = 0;
static unsigned int  lastX = 0;
static unsigned int  lastY = 0;
static unsigned int  RelastX = 0;
static unsigned int  RelastY = 0;

//Action Code
static unsigned int ACTION_DOWN = 0;
static unsigned int ACTION_UP = 1;
static unsigned int ACTION_MOVE = 2;
static unsigned int ACTION_OUT = 3;
static unsigned int ACTION_TOOL_UP = -1;

static unsigned int PEN_WIDTH = 4;//画笔宽度
static unsigned int ERASER_WIDTH = 40;//橡皮擦宽度

static SkBitmap bitmap;
static SkCanvas *canvas;
static SkPaint mPaint;
static SkPaint mEraserPaint;
static SkPaint mStrokesPaint;
static float XScale = 0.089;//0.999;//0.089;//0.059;//depend on pen device
static float YScale = 0.089;//0.999;//0.089;//0.059;

static float mXScale = 0.999;//depend on device
static float mYScale = 0.998;
static bool mIsTest = true;

//手写区域
static int win_x1, win_y1, win_x2, win_y2;

static bool isPen = false;//is a pen
static bool startDrawPoint = false;//start draw point

static int m_pressed_value = 0;//画笔压力

static list <PointStruct> pathList;//save the information of one path with points.
static list <list<PointStruct>> noteList;//save the information of paths.
static bool isTouch = false;


PaintWorker::PaintWorker()
    : Worker("PaintWorker", HAL_PRIORITY_URGENT_DISPLAY)
{
    fprintf(stderr, "new PaintWorker\n");

}
PaintWorker::~PaintWorker()
{
    fprintf(stderr, "delete PaintWorker\n");
    if(rgba_buffer != NULL) {
        free(rgba_buffer);
        rgba_buffer = NULL;
    }
    uninit_getevent();
}


int PaintWorker::Init(int left, int top, int right, int bottom)
{

    ALOGD("---zc---Init left:%d,top:%d,right:%d,bottom:%d", left, top, right, bottom);

    //画笔
    mPaint.setARGB(255, 0, 0, 0);
    mPaint.setStyle(SkPaint::kStroke_Style);
    mPaint.setAntiAlias(true);
    mPaint.setDither(true);
    mPaint.setStrokeWidth(PEN_WIDTH);
    mPaint.setStrokeCap(SkPaint::kRound_Cap);
    mPaint.setStrokeJoin(SkPaint::kRound_Join);
    //橡皮擦
    mEraserPaint.setARGB(255, 255, 255, 255);
    mEraserPaint.setStyle(SkPaint::kStroke_Style);
    mEraserPaint.setAntiAlias(true);
    mEraserPaint.setDither(true);
    mEraserPaint.setStrokeWidth(ERASER_WIDTH);
    mEraserPaint.setStrokeCap(SkPaint::kRound_Cap);
    mEraserPaint.setStrokeJoin(SkPaint::kRound_Join);
    //笔锋
    mStrokesPaint.setARGB(255, 0, 0, 0);
    mStrokesPaint.setStyle(SkPaint::kStroke_Style);
    mStrokesPaint.setAntiAlias(true);
    mStrokesPaint.setDither(true);
    mStrokesPaint.setStrokeWidth(PEN_WIDTH);
    mStrokesPaint.setStrokeCap(SkPaint::kRound_Cap);
    mStrokesPaint.setStrokeJoin(SkPaint::kRound_Join);

    if (init_getevent() != 0) {
        ALOGD("error: PaintWorker did not work!\n");
    }


    int fd = open("/dev/ebc", O_RDWR,0);
    if (fd < 0) {
        ALOGE("open /dev/ebc failed\n");
    }

    struct ebc_buf_info_t ebc_buf_info;

    if(ioctl(fd, EBC_GET_BUFFER_INFO,&ebc_buf_info)!=0) {
        ALOGE("GET_EBC_BUFFER failed\n");
    }
#ifdef SKIA_DRAW_RGB_IMAGE
    rgba_buffer = (void *)malloc(ebc_buf_info.width * ebc_buf_info.height * 4);

    memset(rgba_buffer,0xff,ebc_buf_info.width * ebc_buf_info.height * 4);
    bitmap.allocN32Pixels(ebc_buf_info.width, ebc_buf_info.height);
    bitmap.setPixels((void *)rgba_buffer);
#else
    rgba_buffer = (void *)malloc(ebc_buf_info.width * ebc_buf_info.height);

    memset(rgba_buffer,0xff,ebc_buf_info.width * ebc_buf_info.height);
    SkImageInfo info;
    info = SkImageInfo::Make(ebc_buf_info.width, ebc_buf_info.height, kGray_8_SkColorType,  kOpaque_SkAlphaType); //
    bitmap.installPixels(info, (void *)rgba_buffer, ebc_buf_info.width);
#endif

    close(fd);

    commitWorker.Init();

    commitWorker.set_path_buffer(rgba_buffer);
    commitWorker.setPenWidth(PEN_WIDTH);
    canvas = new SkCanvas(bitmap);
    if(NULL != canvas )
        ALOGD("---canvas exist\n");
    //win_x1 = 0;
    //win_y1 = 0;
    //win_x2 = ebc_buf_info.width;
    //win_y2 = ebc_buf_info.height;
    win_x1 = top;
    win_y1 = right;
    win_x2 = bottom;
    win_y2 = left;

    commitWorker.init_draw_win_info(win_x1, win_y1, win_x2, win_y2);

    return InitWorker();
}
void PaintWorker::onFirstRef()
{
}
void *PaintWorker::Get_path_buffer()
{
    return rgba_buffer!= NULL ? rgba_buffer : NULL;
}
void PaintWorker::ExitPaintWorker()
{
    commitWorker.Exit();
    Exit();
}

void PaintWorker::ReDrawPoint(int x, int y, int action, int penWidth, bool EraserEnable, bool StrokesEnable)
{
    //ALOGD("---start ReDraw -lastX=%d--lastY=%d--x=%d--y=%d--action=%d \n", RelastX, RelastY, x, y, action);
    if(action == ACTION_DOWN) {
    } else if(action == ACTION_MOVE) {
        if(RelastX != 0 || RelastY != 0) {
            if(!EraserEnable) {
                if(!StrokesEnable) {
                    commitWorker.setPenWidth(penWidth);
                    canvas->drawLine(RelastX, RelastY, x, y, mPaint);
                } else {
                    commitWorker.setPenWidth(penWidth);
                    mStrokesPaint.setStrokeWidth(penWidth);
                    canvas->drawLine(RelastX, RelastY, x, y, mStrokesPaint);
                }
            }  else {
                commitWorker.setPenWidth(penWidth);
                canvas->drawLine(RelastX, RelastY, x, y, mEraserPaint);
            }
        }
        RelastX = x;
        RelastY = y;
    } else if (action == ACTION_UP) {
        RelastX = 0;
        RelastY = 0;
    } else if (action == ACTION_OUT) {
        RelastX = 0;
        RelastY = 0;
    }


}

void PaintWorker::ShowDrawPoint(int left, int top, int right, int bottom)
{
    commitWorker.init_draw_win_info(left, top, right, bottom);
    commitWorker.Signal();
}

void PaintWorker::ShowReDraw(int x, int y)
{
    commitWorker.set_win_info(x,y);
    commitWorker.Signal();
}

/*
 * Copyright: Rockchip
 * Author: ZhuangChao
 * Function: Undo
 * Description: 判断noteVector是否大于0，先清除rgba_buffer，再删除noteVector的最后一条数据，遍历noteVector，
 * 往内存里重画一遍，遍历完成送一帧全屏的到驱动，完成撤销，同时重设penWidth，penColor。
 */
int PaintWorker::Undo(int left, int top, int right, int bottom)
{
    if(noteList.size() > 0) {
        noteList.pop_back();
        Clear(0);
        list<list<PointStruct>>::iterator itPath;
        list<PointStruct>::iterator itPoint;
        list<PointStruct> list_tmp;
        for (itPath = noteList.begin(); itPath != noteList.end(); itPath++) {
            list_tmp = *itPath;
            for (itPoint = list_tmp.begin(); itPoint != list_tmp.end(); itPoint++) {
                //ALOGD("----Undo--x:%d,y:%d,m_pressed_value:%d,penColor:%d,penWidth:%d,action:%d \n",
                //itPoint->x, itPoint->y, itPoint->m_pressed_value, itPoint->penColor, itPoint->penWidth, itPoint->action);
                ReDrawPoint(itPoint->x, itPoint->y, itPoint->action, itPoint->penWidth,
                            itPoint->eraserEnable, itPoint->strokesEnable);
            }
        }
        ShowDrawPoint(left, top, right, bottom);
        return 1;
    } else {
        //ALOGD("----noteList.size <= 0");
        return 0;
    }
}

/*
 * Copyright: Rockchip
 * Author: ZhuangChao
 * Function: ReDraw
 * Description: 判断noteVector是否大于0，先调用完整的清屏方法，作500ms的延时等待清屏完成，
 * 遍历noteVector，边画边送驱动，画完后作10ms的延时避免送驱动未完成即有新的不同颜色笔记画入导致BUG，
 * 完成回放，同时重设penWidth，penColor。
 */
/*int PaintWorker::ReDraw(int left, int top, int right, int bottom)
{
    //if(noteVector.size() > 0) {
    if(noteList.size() > 0) {
        Clear(2);
        //延时500ms等待清屏完成
        usleep(500000);
        //ALOGD("----ReDraw--noteVector.size:%d \n", noteVector.size());
        //vector<vector<PointStruct>>::iterator itPath;
        //vector<PointStruct>::iterator itPoint;
        //vector<PointStruct> vec_tmp;
        list<list<PointStruct>>::iterator itPath;
        list<PointStruct>::iterator itPoint;
        list<PointStruct> list_tmp;
        for (itPath = noteList.begin(); itPath != noteList.end(); itPath++) {
            list_tmp = *itPath;
            for (itPoint = list_tmp.begin(); itPoint != list_tmp.end(); itPoint++) {
                //ALOGD("----ReDraw--x:%d,y:%d,m_pressed_value:%d,penColor:%d,penWidth:%d,action:%d \n",
                //itPoint->x, itPoint->y, itPoint->m_pressed_value, itPoint->penColor, itPoint->penWidth, itPoint->action);
                pen_color = itPoint->penColor;
                pen_width = itPoint->penWidth;
                GetPenConfig(&paint);
                ReDrawPoint(itPoint->x, itPoint->y, itPoint->action);
                //延时10ms，避免橡皮擦笔记跟笔的笔记同时在画，导致出错
                usleep(10000);
                ShowReDraw(itPoint->x, itPoint->y);
            }
        }
        return 1;
    } else {
        //ALOGD("----ReDraw--noteVector.size <= 0");
        return 0;
    }
}*/


void PaintWorker::Routine()
{
    input_event e;
    if(isDrawing == 1) {
        return;
    }

    if (get_event(&e, 500) == 0) {
        /*
        *  read axis (x, y)
        */
        if (e.type == EV_ABS && e.code == ABS_PRESSURE) {
            //ALOGD("MyFlash test : ++++++++ press value = %d\n", e.value);
            m_pressed_value = e.value;
        }

        if (e.type == EV_ABS && e.value !=0) {
            if(e.code == ABS_X) { //pen
                x = e.value*XScale;
            } else if(e.code == ABS_Y) {
                y = e.value*YScale;
            }
        }

        /*
        *  the action of point is up
        */
        if (e.type == EV_KEY && e.code == BTN_TOUCH && e.value == 0) {
            isPen = false;
            //ALOGD("---x:%d,y:%d,,win_x1:%d,win_x2:%d,win_y1:%d,win_y2:%d---", x, y, win_x2, win_y1, win_y2);
            if(x > win_x1 && x < win_x2) {
                lastX = 0;
                lastY = 0;
                PointStruct point;
                point.x = x;
                point.y = y;
                point.pressedValue = m_pressed_value;
                point.penColor = PEN_BLACK_COLOR;
                point.penWidth = PEN_WIDTH;
                point.action = ACTION_UP;
                point.eraserEnable = isEraserEnable;
                point.strokesEnable = isStrokesEnable;
                pathList.push_back(point);
                noteList.push_back(pathList);
                sendWritingDataToJava(x, y, m_pressed_value, PEN_BLACK_COLOR, PEN_WIDTH,
                                      ACTION_UP, isEraserEnable, isStrokesEnable);
                //ALOGD("---up--- x:%d,y:%d", x, y);
            } else {
                ALOGD("---outside---");
                PointStruct point;
                point.x = x;
                point.y = y;
                point.pressedValue = m_pressed_value;
                point.penColor = PEN_BLACK_COLOR;
                point.penWidth = PEN_WIDTH;
                point.action = ACTION_OUT;
                point.eraserEnable = isEraserEnable;
                point.strokesEnable = isStrokesEnable;
                pathList.push_back(point);
                noteList.push_back(pathList);
                sendWritingDataToJava(x, y, m_pressed_value, PEN_BLACK_COLOR, PEN_WIDTH,
                                      ACTION_OUT, isEraserEnable, isStrokesEnable);
                return;
            }
        }

        /*
        *  the action of point is down
        */
        if (e.type == EV_KEY && e.code == BTN_TOUCH && e.value == 1) {
            isTouch = true;
            commitWorker.changeOverlay(true);
            isPen = true;
            pathList.clear();
            PointStruct point;
            point.x = x;
            point.y = y;
            point.pressedValue = m_pressed_value;
            point.penColor = PEN_BLACK_COLOR;
            point.penWidth = PEN_WIDTH;
            point.action = ACTION_DOWN;
            point.eraserEnable = isEraserEnable;
            point.strokesEnable = isStrokesEnable;
            pathList.push_back(point);
            sendWritingDataToJava(point.x, point.y, point.pressedValue, point.penColor,
                                  point.penWidth,point.action, point.eraserEnable, point.strokesEnable);
            //ALOGD("---down--- x:%d,y:%d", x, y);
        }

        /*
        *  the action of point is move
        */
        if (e.type == EV_SYN) {
            if(isPen) { //touchscreen or pen and touch
                if (x>=win_x1 && x<=win_x2 && y>=win_y1 && y<=win_y2) {
                    //ALOGD("---start drawline -lastX=%d--lastY=%d--x=%d--y=%d \n",lastX,lastY,x,y);
                    if(lastX != 0 || lastY != 0) {
                        PointStruct point;
                        if(!isEraserEnable) {
                            if(!isStrokesEnable) {
                                //ALOGD("---start drawline -lastX=%d--lastY=%d--x=%d--y=%d \n",lastX,lastY,x,y);
                                commitWorker.setPenWidth(PEN_WIDTH);
                                canvas->drawLine(lastX, lastY, x, y, mPaint);
                                commitWorker.set_win_info(x, y);
                                if (x != lastX || y != lastY)
                                    commitWorker.Signal();
                                point.x = x;
                                point.y = y;
                                point.pressedValue = m_pressed_value;
                                point.penColor = PEN_BLACK_COLOR;
                                point.penWidth = PEN_WIDTH;
                                point.action = ACTION_MOVE;
                                point.eraserEnable = isEraserEnable;
                                point.strokesEnable = isStrokesEnable;
                            } else {
                                int pen_width = 4;
                                if (m_pressed_value <= 2000) {
                                    pen_width = 1;
                                } else if (m_pressed_value > 2000 && m_pressed_value <= 3200) {
                                    pen_width = ceil((m_pressed_value - 2000) / 300) + 1;
                                } else if (m_pressed_value > 3200) {
                                    pen_width = ceil((m_pressed_value - 3200) / 200) + 5;
                                }
                                //ALOGD("---start drawline -lastX=%d--lastY=%d--x=%d--y=%d \n",lastX,lastY,x,y);
                                commitWorker.setPenWidth(pen_width);
                                mStrokesPaint.setStrokeWidth(pen_width);
                                canvas->drawLine(lastX, lastY, x, y, mStrokesPaint);
                                commitWorker.set_win_info(x, y);
                                if (x != lastX || y != lastY)
                                    commitWorker.Signal();
                                point.x = x;
                                point.y = y;
                                point.pressedValue = m_pressed_value;
                                point.penColor = PEN_BLACK_COLOR;
                                point.penWidth = pen_width;
                                point.action = ACTION_MOVE;
                                point.eraserEnable = isEraserEnable;
                                point.strokesEnable = isStrokesEnable;
                            }

                        } else {
                            commitWorker.setPenWidth(ERASER_WIDTH);
                            canvas->drawLine(lastX, lastY, x, y, mEraserPaint);
                            commitWorker.set_win_info(x, y);
                            if (x != lastX || y != lastY)
                                commitWorker.Signal();
                            point.x = x;
                            point.y = y;
                            point.pressedValue = m_pressed_value;
                            point.penColor = PEN_ALPHA_COLOR;
                            point.penWidth = ERASER_WIDTH;
                            point.action = ACTION_MOVE;
                            point.eraserEnable = isEraserEnable;
                            point.strokesEnable = isStrokesEnable;
                        }
                        pathList.push_back(point);
                        sendWritingDataToJava(point.x, point.y, point.pressedValue, point.penColor,
                                              point.penWidth,point.action, point.eraserEnable, point.strokesEnable);
                    }
                    lastX = x;
                    lastY = y;
                } else {
                    lastX = 0;
                    lastY = 0;
                }
            }
        }
    }
    return;
}


void PaintWorker::SetPenOrEraserMode(bool isEraserEnable)
{
    this->isEraserEnable = isEraserEnable;
}

void PaintWorker::SetStrokesMode(bool isStrokesEnable)
{
    this->isStrokesEnable = isStrokesEnable;
}

void PaintWorker::SetDrawingStatus(int isDrawing)
{
    this->isDrawing = isDrawing;
}


/*bool PaintWorker::GetPenConfig(SkPaint *paint)
{
    if (pen_color != pen_old_color) {
        if (pen_color == PEN_ALPHA_COLOR) {
            paint->setARGB(255, 255, 255, 255);
        }
        if (pen_color == PEN_BLACK_COLOR)
            paint->setARGB(255, 0, 0, 0);
        if (pen_color == PEN_WHITE_COLOR)
            paint->setARGB(255, 30, 30, 30);
        pen_old_color = pen_color;
    }
    if (pen_width != pen_old_width) {
        paint->setStrokeWidth(pen_width);
        pen_old_width = pen_width;
        commitWorker.setPenWidth(pen_width);
    }
    return true;
}*/

/*
 * Copyright: Rockchip
 * Author: ZhuangChao
 * Function: clear
 * Description: There are three clearModes, 1.Use the incomplete clearScreen method;
 * 2.Clear the noteVector and use the complete clearScreen method;
 * 3.Use the complete clearScreen method;
 * Input: The clearMode is the mode to control clearing, it is 0, 1, or 2.
 */
void PaintWorker::Clear(int clearMode)
{
    if(clearMode == 0) {//只清除rga buffer
        commitWorker.clearScreen(false);
    } else if(clearMode == 1) {//清空notelist，清除rga_buffer、gray16_buffer
        noteList.clear();
        commitWorker.clearScreen(true);
    } else if (clearMode == 2) {//清除rga_buffer、gray16_buffer,送显
        commitWorker.clearScreen(true);
    }
}

void PaintWorker::Dump(void)
{
    commitWorker.dump();
}

list<PointStruct> PaintWorker::GetPathList()
{
    ALOGD("--GetPathList--pathList.size:%d", pathList.size());
    return pathList;
}

void PaintWorker::TestDraw(bool isTest)
{
    ALOGD("--TestDraw--isTest:%d", isTest);
    mIsTest = isTest;
    if(mIsTest) {
        RandomDraw();
    }
}

void PaintWorker::RandomDraw()
{
    int testX = 0;
    int textY = 0;
    int testLastX = 0;
    int testLastY = 0;
    while(mIsTest) {
        testX = (rand() % (win_x2 - win_x1 + 1)) + win_x1;
        textY = (rand() % (win_y2 - win_y1 + 1)) + win_y1;
        ALOGD("--TestDraw--testX:%d,textY:%d", testX, textY);
        usleep(50000);
        if(!(testLastX == 0 && testLastY == 0)) {
            canvas->drawLine(testLastX, testLastY, testX, textY, mPaint);
            commitWorker.set_win_info(testX, textY);
            if (testX != testLastX || textY != testLastY)
                commitWorker.Signal();
        }
        testLastX = testX;
        testLastY = textY;
    }

}

