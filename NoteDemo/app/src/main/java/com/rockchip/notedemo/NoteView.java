package com.rockchip.notedemo;

import android.content.Context;
import android.graphics.Rect;
import android.util.AttributeSet;
import android.util.Log;
import android.view.View;

public class NoteView extends View {
    private static final String TAG = "NoteView";
    private NoteJNI mNativeJNI;

    public NoteView(Context context) {
        super(context);
		Log.d(TAG, "NoteView1");
        initView();
    }

    public NoteView(Context context, AttributeSet attrs) {
        super(context, attrs);
		Log.d(TAG, "NoteView2");
        initView();
    }

    private void initView() {
        mNativeJNI = new NoteJNI();
        invalidate();
    }

    /*
     * 初始化jni相关
     * 参数 rect:View边界距离屏幕的距离值px
     * 参数 bkPng:设置手写背景
     */
    public int initNative(Rect rect) {
        Log.d(TAG, "Flash test : +++++++++ initNative() rect = " + rect);
        int initStatus = init(rect);
        return initStatus;
    }

    private int init(Rect rect) {
		int initStatus = mNativeJNI.init(rect);
        invalidate();
        return initStatus;
    }

    public void exitNativeOnly() {
        mNativeJNI.native_exit();
    }

}
