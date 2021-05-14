package com.rockchip.notedemo;

import android.content.Context;
import android.graphics.Rect;
import android.os.Handler;
import android.os.Message;
import android.util.Log;

import java.math.BigDecimal;
import java.util.ArrayList;
import java.util.Vector;

public class NoteJNI {
    private static final String TAG = "NoteJNI";

    private static Context mContext;
    private static NoteView mNoteView;
    private static Long mStartTime;
    private static Long mEndTime;
    private static Handler mPointHandler = null;
    public static final int MSG_FLAG_DRAW = 0;
    private static int UI_Height;
    private static int mScreenW;
    // JNI
    public native int native_init(Rect rect);
    public native int native_exit();
    public native int native_clear(int clearMode);
    public native int native_undo(int left, int top, int right, int bottom);
    public native int native_redraw(int left, int top, int right, int bottom);
    public native int native_eraser(boolean isEraserEnable);
    public native int native_set_is_drawing(int isDrawing);
    public native int native_recovery(int left, int top, int right, int bottom);
    public native int native_change_overlay(int isEnableOverlay);
    public native int native_strokes(boolean isStrokesEnable);
    public native int native_dump();
    public native int native_test_draw(boolean isTest);
    public native int native_show_draw_point(int left, int top, int right, int bottom);
    public static native ArrayList<PointStruct> native_get_notelist();

    public NoteJNI(Context context) {
        Log.d(TAG, "NoteJNI");
        mContext = context;
        getClassLoader();
        System.loadLibrary("paintworker");
    }

    public NoteJNI() {
        Log.d(TAG, "NoteJNI");
        getClassLoader();
        System.loadLibrary("paintworker");
    }

    public int init(Rect rect) {
        Log.d(TAG, "Flash test : ++++++++++ init() rect = " + rect);
        UI_Height = rect.top;
        mScreenW = rect.left;
        int initStatus = native_init(rect);
        return initStatus;
    }

    public static ClassLoader getClassLoader() {
        Log.d(TAG,"zj add getClassLoader");
        return NoteJNI.class.getClassLoader();
    }

    public static void receiveWritingDataEvent(int x, int y, int pressedValue, int penColor, int penWidth,
                                               int action, boolean isEraserEnable, boolean isStrokesEnable) {
        //Convert handwriting data
        int Android_X = mScreenW - y;
        int Android_Y = x - UI_Height;
        x = Android_X;
        y = Android_Y;
        PointStruct pointStruct = new PointStruct(x, y, pressedValue, penColor,
                penWidth, action, isEraserEnable, isStrokesEnable);
        Message msg = mPointHandler.obtainMessage();
        msg.what = MSG_FLAG_DRAW;
        msg.obj = (Object) pointStruct;
        msg.sendToTarget();
    }

    public static void receiveUpActionEvent() {
        //MainActivity.mView.postInvalidate();
        //native_change_overlay(0);
    }

    public static void forceUpdateJava() {
        Log.d(TAG, "forceUpdateJava: ");
        //Log.d(TAG, "Flash test : ++++++++++ receiveEMREvent() (x, y, press, acttion) = (" + x + ", " + y + ",  " + press + ", " + action + ")");
        /*Log.d(TAG,"forceUpdateJava");
		if(mPointHandler == null) {
            Log.i(TAG, "Flash test : ++++ forceUpdateJava() mPointHandler is null");
            return;
        }

        Message msg = mPointHandler.obtainMessage();
        msg.what = MSG_FLAG_UPDATE;
        msg.sendToTarget();*/
    }

    public void setPointHandler(Handler handler) {
        mPointHandler = handler;
    }
}
