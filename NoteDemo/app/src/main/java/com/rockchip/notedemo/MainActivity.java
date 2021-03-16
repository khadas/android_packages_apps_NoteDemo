package com.rockchip.notedemo;

import android.app.Activity;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ActivityInfo;
import android.graphics.Color;
import android.graphics.Rect;
import android.graphics.drawable.Drawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.util.DisplayMetrics;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.CompoundButton;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;

import static java.lang.Thread.sleep;

public class MainActivity extends Activity {
    private static final String TAG = "MainActivity";

    private static Context mContext;
    private static Handler mHandler;

    private static NoteView mView;
    private Button mBackgroundBtn;
    private Button mCancelBtn;
    private Button mRedrawBtn;
    private Button mUndoBtn;
    private Button mClearBtn;
    private CheckBox mEdgeCheck;
    private CheckBox mEraserCheck;

    private NoteJNI mNativeJNI;

    private static int mScreenH;
    private static int mScreenW;
    private static int mLeft;
    private static int mTop;
    private static int mRight;
    private static int mBottom;

    private final static int mPenMode = 3;//画笔模式
    private final static int mEraserMode = 4;//橡皮擦模式

    private boolean buttonLock = false;
    private int[] mDrawableIDs = {R.drawable.background1, R.drawable.background2, R.drawable.background3,
            R.drawable.background4, R.drawable.background5, R.drawable.background6,
            R.drawable.background7, R.drawable.background8, R.drawable.background9,
            R.drawable.background10};
    private int mDrawable = 0;
    private static final int CHANGE_BACKGROUND = 0;

    private Handler handler=new Handler() {
        @Override
        public void handleMessage(Message msg) {
            switch (msg.what) {
                case CHANGE_BACKGROUND:
                    Drawable drawable = (Drawable) msg.obj;
                    View temp = findViewById(R.id.note_view);
                    /*Drawable drawable1 = getResources().getDrawable(R.drawable.white);
                    temp.setBackground(drawable1);*/
                    //mNativeJNI.native_show_draw_point(mTop, mRight, mBottom, mLeft);

                    temp.setBackground(drawable);

                    break;
            }
        }
    };

    private Runnable mRunnable = new Runnable() {
        public void run() {
            int count = 0;
            while(mView.getHeight() <= 0) {
                try {
                    Thread.sleep(50);
                } catch (InterruptedException e) {
                    // TODO Auto-generated catch block
                    e.printStackTrace();
                }
                if (count++ > 40) {
                    Log.d(TAG, "Flash test : ++++++++ removeCallbacks");
                    mHandler.removeCallbacks(mRunnable);
                    System.exit(0);
                }
                Log.d(TAG, "Flash test : ++++++++ mView.getHeight() = " + mView.getHeight() + ", count = " + count);
            }
            Log.d(TAG, "mView.getHeight(): " + mView.getHeight());
            mLeft = mScreenW;
            mTop = mScreenH - mView.getHeight();
            mRight = 0;
            mBottom = mScreenH;
            mView.initNative(new Rect(mLeft, mTop, mRight, mBottom));
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        Log.d(TAG, "Flash test : +++++++ onCreate()");
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        mContext = MainActivity.this;
        //设置竖屏
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        mNativeJNI = new NoteJNI();
        mBackgroundBtn = (Button) findViewById(R.id.background);
        mBackgroundBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                new Thread(){
                    @Override
                    public void run() {
                        if(!buttonLock) {
                            buttonLock = true;
                            //需要在子线程中处理的逻辑
                            //mNativeJNI.native_clear(1);
                            mNativeJNI.native_change_overlay(0);
                            Log.d(TAG, "mDrawable: " + mDrawable);
                            Drawable drawable = getResources().getDrawable(mDrawableIDs[mDrawable]);
                            Message changeBGMessage = new Message();
                            changeBGMessage.what = CHANGE_BACKGROUND;
                            changeBGMessage.obj = drawable;
                            handler.sendMessage(changeBGMessage);
                            /*try {
                                Thread.sleep(500);
                            } catch (InterruptedException e) {
                                e.printStackTrace();
                            }
                            String einkMode = getProperty("sys.eink.one_full_mode_timeline", null);
                            int einkModeInt = (int)einkMode.indexOf(einkMode) + 1;
                            String einkModeStr = ""+einkModeInt;
                            Log.d(TAG, "einkModeStr: " + einkModeStr);
                            setProperty("sys.eink.one_full_mode_timeline",einkModeStr);
                            View temp = findViewById(R.id.note_view);
                            temp.postInvalidate();*/
                            mDrawable++;
                            if(mDrawable >= 10)
                                mDrawable = 0;
                            try {
                                Thread.sleep(500);
                            } catch (InterruptedException e) {
                                e.printStackTrace();
                            }
                            mNativeJNI.native_change_overlay(1);
                            mNativeJNI.native_show_draw_point(mTop, mRight, mBottom, mLeft);
                            buttonLock = false;
                        }
                    }
                }.start();
            }
        });

        mRedrawBtn = (Button) findViewById(R.id.redraw);
        mRedrawBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                new Thread(){
                    @Override
                    public void run() {
                        if(!buttonLock) {
                            buttonLock = true;
                            //需要在子线程中处理的逻辑
                            mNativeJNI.native_set_is_drawing(1);
                            mNativeJNI.native_redraw(mTop, mRight, mBottom, mLeft);
                            mNativeJNI.native_set_is_drawing(0);
                            buttonLock = false;
                        }
                    }
                }.start();
            }
        });

        mCancelBtn = (Button) findViewById(R.id.cancel);
        mCancelBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                mNativeJNI.native_clear(1);
                MainActivity.this.finish();
            }
        });

        mUndoBtn = (Button) findViewById(R.id.undo);
        mUndoBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                new Thread(){
                    @Override
                    public void run() {
                        if(!buttonLock) {
                            buttonLock = true;
                            //需要在子线程中处理的逻辑
                            mNativeJNI.native_set_is_drawing(1);
                            mNativeJNI.native_undo(mTop, mRight, mBottom, mLeft);
                            mNativeJNI.native_set_is_drawing(0);
                            buttonLock = false;
                        }
                    }
                }.start();
            }
        });

        mClearBtn = (Button) findViewById(R.id.clear);
        mClearBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                if(!buttonLock) {
                    buttonLock = true;
                    mNativeJNI.native_clear(1);
                    buttonLock = false;
                }
            }
        });

        mEdgeCheck = (CheckBox) findViewById(R.id.edge);
        mEdgeCheck.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton buttonView, boolean isChecked) {
                if(isChecked) {
                    mNativeJNI.native_edge_of_pen(1);
                } else {
                    mNativeJNI.native_eraser(mPenMode);
                    mNativeJNI.native_edge_of_pen(0);
                }
            }
        });

        mEraserCheck = (CheckBox) findViewById(R.id.eraser);
        mEraserCheck.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton buttonView, boolean isChecked) {
                if(isChecked) {
                    mNativeJNI.native_eraser(mEraserMode);
                } else {
                    mNativeJNI.native_eraser(mPenMode);
                }
            }
        });

        mView = (NoteView) findViewById(R.id.note_view);
        Log.d(TAG, "getHeight: " + mView.getHeight());

        DisplayMetrics metrics = new DisplayMetrics();
        metrics = getApplicationContext().getResources().getDisplayMetrics();
        mScreenW = metrics.widthPixels;
        mScreenH = metrics.heightPixels;
        Log.d(TAG, "mScreenW: " + mScreenW);
        Log.d(TAG, "mScreenH: " + mScreenH);
        mHandler = new Handler();
        mHandler.postDelayed(mRunnable, 100);
        final IntentFilter filter = new IntentFilter();
        // 屏幕灭屏广播
        filter.addAction(Intent.ACTION_SCREEN_OFF);
        // 屏幕亮屏广播
        filter.addAction(Intent.ACTION_SCREEN_ON);
        // 屏幕解锁广播
        filter.addAction(Intent.ACTION_USER_PRESENT);
        //注册home键广播
        filter.addAction(Intent.ACTION_CLOSE_SYSTEM_DIALOGS);
        BroadcastReceiver mBatInfoReceiver = new BroadcastReceiver() {
            @Override
            public void onReceive(final Context context, final Intent intent) {
                Log.d(TAG, "onReceive");
                String action = intent.getAction();

                if (Intent.ACTION_SCREEN_ON.equals(action)) {
                    Log.d(TAG, "screen on");
                    new Thread(){
                        @Override
                        public void run() {
                            if(!buttonLock) {
                                try {
                                    Thread.sleep(1000);
                                } catch (InterruptedException e) {
                                    e.printStackTrace();
                                }
                                buttonLock = true;
                                //需要在子线程中处理的逻辑
                                mNativeJNI.native_set_is_drawing(1);
                                mNativeJNI.native_recovery(mTop, mRight, mBottom, mLeft);
                                mNativeJNI.native_set_is_drawing(0);
                                buttonLock = false;
                            }
                        }
                    }.start();
                } else if (Intent.ACTION_SCREEN_OFF.equals(action)) {
                    Log.d(TAG, "screen off");
                } else if (Intent.ACTION_USER_PRESENT.equals(action)) {
                    Log.d(TAG, "screen unlock");
                } else if (Intent.ACTION_CLOSE_SYSTEM_DIALOGS.equals(action)) {
                    Log.d(TAG, "ACTION_CLOSE_SYSTEM_DIALOGS");
                    mNativeJNI.native_clear(1);
                    MainActivity.this.finish();
                }
            }
        };
        Log.d(TAG, "registerReceiver");
        registerReceiver(mBatInfoReceiver, filter);
    }

    @Override
    public void onResume() {
        Log.d(TAG, "Flash test : +++++++ onResume()");
        setProperty("sys.penwritemode.enable", "1");
        super.onResume();
    }

    @Override
    public void onPause() {
        Log.d(TAG, "Flash test : +++++++ onPause()");
        setProperty("sys.penwritemode.enable","0");
        super.onPause();
    }

    @Override
    public void onDestroy() {
        Log.d(TAG, "Flash test : +++++++ onDestroy()");
        mNativeJNI.native_clear(1);
        mHandler.removeCallbacks(mRunnable);
        mHandler = null;
        mView.exitNativeOnly();
        System.exit(0);
        super.onDestroy();
    }

    public static String getProperty(String key, String defaultValue) {
        String value = defaultValue;
        try {
            Class c = Class.forName("android.os.SystemProperties");
            Method get = c.getMethod("get", String.class);
            value = (String)(get.invoke(c, key));
        } catch (Exception e) {
            e.printStackTrace();
        } finally {
            return value;
        }
    }

    public static void setProperty(String key, String penDrawMode) {
        try {
            Class c = Class.forName("android.os.SystemProperties");
            Method set = c.getMethod("set", String.class, String.class);
            set.invoke(c, key, penDrawMode);
        } catch (Exception e) {
            e.printStackTrace();
        }
    }
}
