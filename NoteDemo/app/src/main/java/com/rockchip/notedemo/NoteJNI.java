package com.rockchip.notedemo;

import android.graphics.Rect;
import android.util.Log;

import java.util.Vector;

public class NoteJNI {
    private static final String TAG = "NoteJNI";

    // JNI
    public native int native_init(Rect rect);
    public native int native_exit();
    public native int native_clear(int clearMode);
    public native int native_undo(int left, int top, int right, int bottom);
    public native int native_redraw(int left, int top, int right, int bottom);
    public native int native_eraser(int mode);
    public native int native_set_is_drawing(int isDrawing);
    public native int native_recovery(int left, int top, int right, int bottom);
    public native int native_change_overlay(int isEnableOverlay);
    public native int native_edge_of_pen(int isEnablePenEdge);
    public native int native_show_draw_point(int left, int top, int right, int bottom);

    public NoteJNI() {
        Log.d(TAG, "NoteJNI");
        getClassLoader();
        System.loadLibrary("paintworker");
    }

    public int init(Rect rect) {
        Log.d(TAG, "Flash test : ++++++++++ init() rect = " + rect);
        int initStatus = native_init(rect);
        return initStatus;
    }

    public static ClassLoader getClassLoader() {
        Log.d(TAG,"zj add getClassLoader");
        return NoteJNI.class.getClassLoader();
    }

    public static void receiveEMREvent(int x, int y, int press, int mode, int action) {
       /* Log.d(TAG, "Flash test : ++++++++++ receiveEMREvent() " + x + ", " + y + ",  " + press + ", " + mode + "," + action + ")");
		if(mPointHandler == null) {
            Log.i(TAG, "Flash test : ++++ receiveEMREvent() mPointHandler is null");
            return;
        }

        Message msg = mPointHandler.obtainMessage();
        FlashPoint point = new FlashPoint(x, y, press, mode, action);
        msg.what = MSG_FLAG_TOUCH;
        msg.obj = (Object) point;
        msg.sendToTarget();*/
    }

    public static void forceUpdateJava() {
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
}
