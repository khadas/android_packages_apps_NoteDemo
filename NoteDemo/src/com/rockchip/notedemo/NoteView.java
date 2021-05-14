package com.rockchip.notedemo;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.PorterDuff;
import android.graphics.PorterDuffXfermode;
import android.graphics.Rect;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.Drawable;
import android.os.Environment;
import android.os.Handler;
import android.os.Message;
import android.util.AttributeSet;
import android.util.Log;
import android.view.View;
import android.widget.Toast;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.Timer;
import java.util.TimerTask;

import static java.lang.Math.ceil;
import static java.lang.Math.log;

public class NoteView extends View {
    private static final String TAG = "NoteView";
    private static final int PEN_WIDTH_DEFAULT = 4;
    private static final int ERASER_WIDTH_DEFAULT = 40;
    private static Context mContext;
    private static NoteJNI mNativeJNI;

    private int[] mDrawableIDs = {R.drawable.background1, R.drawable.background2, R.drawable.background3,
            R.drawable.background4, R.drawable.background5, R.drawable.background6,
            R.drawable.background7, R.drawable.background8, R.drawable.background9,
            R.drawable.background10};
    private int mDrawable = -1;
    private Canvas mCanvas = null;
    private static Bitmap mBitmap =null; //绘制当前页面使用
    private Bitmap mNullBitmap = null;
    private Paint mPaint;//普通画笔
    private Paint mEraserPaint;//橡皮擦
    private Paint mStrokesPaint;//笔锋
    private int mLastX = 0;
    private int mLastY = 0;
    private static boolean startDrawLine = false;//start draw point
    private static ArrayList<PointStruct> mPointList;//存储所有点的数据
    private static ArrayList<PointStruct> mPathList;//存储单条线段的数据
    private static ArrayList<ArrayList<PointStruct>> mNoteList;//存储所有线段的数据
    private static ArrayList<ArrayList<PointStruct>> mRevokeNoteList;//存储撤销线段的数据
    private PenThread mPenThread;
    private int mCount = 0;
    private int mSize = 0;
    public static int mViewWidth;
    public static int mViewHeight;
    private static Timer mTimer;
    public static boolean isChangeOverlay = false;
    public static boolean isEraserEnable = false;
    public static boolean isStrokesEnable = false;
    public static boolean isUndoEnable = false;
    private static final int CHANGE_BACKGROUND = 0;

    public NoteView(Context context) {
        super(context);
        mContext = context;
		Log.d(TAG, "NoteView1");
        initView();
    }

    public NoteView(Context context, AttributeSet attrs) {
        super(context, attrs);
        mContext = context;
		Log.d(TAG, "NoteView2");
        initView();
    }

    private Handler handler=new Handler() {
        @Override
        public void handleMessage(Message msg) {
            switch (msg.what) {
                case CHANGE_BACKGROUND:
                    Drawable drawable = (Drawable) msg.obj;
                    setBackground(drawable);
                    break;
            }
        }
    };

    @Override
    protected void onDraw(android.graphics.Canvas canvas) {
        super.onDraw(canvas);
        Log.d(TAG, "isChangeOverlay: " + isChangeOverlay + ",isEraserEnable: " + isEraserEnable);
        if(mBitmap != null && mNullBitmap != null) {
            if (isEraserEnable) {
                canvas.drawBitmap(mNullBitmap, 0, 0, null);
                isUndoEnable = false;
            } else {
                canvas.drawBitmap(mBitmap, 0, 0, null);
            }
            if (isChangeOverlay && !isEraserEnable) {
                mNativeJNI.native_change_overlay(0);
                isChangeOverlay = false;
            }
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        Log.d(TAG, "hasFocus: " + hasFocus);
        if(!hasFocus) {
            isChangeOverlay = true;
            postInvalidate();
            //mNativeJNI.native_change_overlay(0);
            mNativeJNI.native_set_is_drawing(1);
        } else {
            mNativeJNI.native_set_is_drawing(0);
        }
        super.onWindowFocusChanged(hasFocus);
    }

    private void initView() {
        //画笔
        mPaint = new Paint();
        mPaint.setStyle(Paint.Style.STROKE);
        mPaint.setAntiAlias(true);
        mPaint.setDither(true);
        mPaint.setStrokeWidth(PEN_WIDTH_DEFAULT);
        mPaint.setStrokeJoin(Paint.Join.ROUND);
        mPaint.setStrokeCap(Paint.Cap.ROUND);
        mPaint.setColor(Color.BLACK);
        //橡皮擦
        mEraserPaint = new Paint();
        //采用PorterDuff.Mode.CLEAR，图像覆盖处所有像素点的alpha和color都为0
        mEraserPaint.setXfermode(new PorterDuffXfermode(PorterDuff.Mode.CLEAR));
        mEraserPaint.setStyle(Paint.Style.STROKE);
        mEraserPaint.setAntiAlias(true);
        mEraserPaint.setDither(true);
        mEraserPaint.setStrokeWidth(ERASER_WIDTH_DEFAULT);
        mEraserPaint.setStrokeJoin(Paint.Join.ROUND);
        //重点 解决擦除残留问题
        mEraserPaint.setStrokeCap(Paint.Cap.ROUND);
        //笔锋
        mStrokesPaint = new Paint();
        mStrokesPaint.setStyle(Paint.Style.STROKE);
        mStrokesPaint.setAntiAlias(true);
        mStrokesPaint.setDither(true);
        mStrokesPaint.setStrokeWidth(PEN_WIDTH_DEFAULT);
        mStrokesPaint.setStrokeJoin(Paint.Join.ROUND);
        mStrokesPaint.setStrokeCap(Paint.Cap.ROUND);
        mStrokesPaint.setColor(Color.BLACK);
        mPointList = new ArrayList<PointStruct>();
        mPathList = new ArrayList<PointStruct>();
        mNoteList = new ArrayList<ArrayList<PointStruct>>();
        mRevokeNoteList = new ArrayList<ArrayList<PointStruct>>();
        mNativeJNI = new NoteJNI(mContext);
        mPenThread = new PenThread();
    }

    private void initBitmap() {
        //createBGBitmap();
        createNoteBitamp();
    }

    private void createNoteBitamp() {
        if (mBitmap == null) {
            mBitmap = Bitmap.createBitmap(mViewWidth, mViewHeight, Bitmap.Config.ARGB_8888);
        }
        //空Bitmap
        if (mNullBitmap == null) {
            mNullBitmap = Bitmap.createBitmap(mViewWidth, mViewHeight, Bitmap.Config.ARGB_8888);
        }
        if (mCanvas == null) {
            mCanvas = new Canvas();
            mCanvas.setBitmap(mBitmap);
        }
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
        if(mPointList != null) {
            mPointList.clear();
        }
        if(mNoteList != null) {
            mNoteList.clear();
        }
        mViewWidth = getWidth();
        mViewHeight = getHeight();
        initBitmap();
        int initStatus = mNativeJNI.init(rect);
        mNativeJNI.setPointHandler(mPointHandler);
        mPenThread.start();
        invalidate();
        return initStatus;
    }

    public void exitNativeOnly() {
        mNativeJNI.native_exit();
    }

    public void clear() {
        if (mBitmap != null) {
            Log.d(TAG, "clear: ");
            mBitmap.eraseColor(Color.TRANSPARENT);
        }
        if (mPointList != null) {
            mPointList.clear();
            mCount = 0;
        }
        if (mPointList != null) {
            mNoteList.clear();
        }
        if (mPathList != null) {
            mPathList.clear();
        }
        postInvalidate();
    }

    public void drawPoint(PointStruct pointStruct){
        //Log.d(TAG, "---zc---x,y,lastx,lasty: " + pointStruct.x + "," + pointStruct.y
                //+ "," + mLastX + "," + mLastY + ",pointStruct.action" + pointStruct.action);
        //Log.d(TAG, "pointStruct.action: " + pointStruct.action);
        if (mBitmap == null || mCanvas == null) {
            Log.d(TAG, "mBitmap == null || mCanvas == null ");
        }
        if (pointStruct.action == PointStruct.ACTION_DOWN) {
            //Log.d(TAG, "down");
            if(mTimer != null) {
                mTimer.cancel();
            }
        } else if (pointStruct.action == PointStruct.ACTION_MOVE) {
            if (mLastX != 0 || mLastY != 0) {
                if (!pointStruct.eraserEnable) {
                    if(!pointStruct.strokesEnable) {
                        Log.d(TAG, "pointStruct.x: " + pointStruct.x + ",pointStruct.y:" + pointStruct.y
                        + ",lastX:" + mLastX + ",lastY:" + mLastY +",pointStruct.action:" + pointStruct.action);
                        mCanvas.drawLine(pointStruct.x, pointStruct.y, mLastX, mLastY, mPaint);
                    } else {
                        //Log.d(TAG, "pointStruct.strokesEnable:" + pointStruct.strokesEnable);
                        mStrokesPaint.setStrokeWidth(pointStruct.penWidth);
                        mCanvas.drawLine(pointStruct.x, pointStruct.y, mLastX, mLastY, mStrokesPaint);
                    }
                } else {
                    mCanvas.drawLine(pointStruct.x, pointStruct.y, mLastX, mLastY, mEraserPaint);
                }
            }
            mLastX = pointStruct.x;
            mLastY = pointStruct.y;
        } else if (pointStruct.action == PointStruct.ACTION_UP) {
            mLastX = 0;
            mLastY = 0;
            //Log.d(TAG, "up");
            //mNativeJNI.native_change_overlay(0);
        } else if (pointStruct.action == PointStruct.ACTION_OUT) {
            mLastX = 0;
            mLastY = 0;
            //Log.d(TAG, "out");
        } else if (pointStruct.action == PointStruct.ACTION_TOOL_UP) {
            //Log.d(TAG, "tool up: ");
            //mTimer = new Timer();
            //MyTask myTask = new MyTask();
            //mTimer.schedule(myTask, 2000);
        }
    }

    private class MyTask extends TimerTask {
        @Override
        public void run() {
            try {
                Log.d(TAG, "MyTask: ");
                postInvalidate();
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
    }

    private Handler mPointHandler = new Handler() {
        @Override
        public void handleMessage(Message msg) {
            int what = msg.what;
            if (what == NoteJNI.MSG_FLAG_DRAW) {
                PointStruct pointStruct = (PointStruct) msg.obj;
                if (mPointList.add(pointStruct)) {
                    //Log.d(TAG, "---message---x,y,action: " + pointStruct.x + "," +pointStruct.y + "," + pointStruct.action);
                    mSize++;
                }
                if (pointStruct.action == PointStruct.ACTION_DOWN) {
                    mPathList = new ArrayList<PointStruct>();
                    //mPathList.clear();
                    mPathList.add(pointStruct);
                } else if (pointStruct.action == PointStruct.ACTION_MOVE) {
                    mPathList.add(pointStruct);
                } else if (pointStruct.action == PointStruct.ACTION_UP) {
                    mPathList.add(pointStruct);
                    mNoteList.add(mPathList);
                } else if (pointStruct.action == PointStruct.ACTION_OUT) {
                    mPathList.add(pointStruct);
                    mNoteList.add(mPathList);
                }
            }
        }
    };

    private class PenThread extends Thread {
        public boolean canRun = true;
        public PenThread() {
        }

        public void setEnable(boolean enable) {
            canRun = enable;
        }
        @Override
        public void run() {
            while (canRun) {
                int size = mPointList.size();
                if (size > mCount) {
                    try {
                        Thread.sleep(5);
                    } catch (InterruptedException e) {
                        // TODO Auto-generated catch block
                        e.printStackTrace();
                    }
                    while ((size - mCount) >0) {
                        //Log.d(TAG, "mPointList.size(): " + mPointList.size());
                        //Log.d(TAG, "mCount: " + mCount);
                        PointStruct pointStruct = mPointList.get(mCount);
                        //Log.d(TAG, "---penThread---x,y,action: " + pointStruct.x + "," +pointStruct.y + "," + pointStruct.action);
                        if (pointStruct != null) {
                            drawPoint(pointStruct);
                        }
                        mCount++;
                    }
                }
                try {
                    Thread.sleep(5);
                } catch (InterruptedException e) {
                    // TODO Auto-generated catch block
                    e.printStackTrace();
                }
            }
        }
    }

    public void unDo() {
        if (mNoteList.size() > 0) {
            //把最后一条线段数据添加到mRevokeNoteList中
            mRevokeNoteList.add(mNoteList.get(mNoteList.size() - 1));
            //mNoteList删除最后一条数据
            Log.d(TAG, "mNoteList1: " + mNoteList.size());
            mNoteList.remove(mNoteList.size() - 1);
            Log.d(TAG, "mNoteList2: " + mNoteList.size());
            mBitmap.eraseColor(Color.TRANSPARENT);
            postInvalidate();
            try {
                Thread.sleep(500);
            } catch (InterruptedException e) {
                // TODO Auto-generated catch block
                e.printStackTrace();
            }
            //遍历删除后的mNoteList
            for(ArrayList<PointStruct> list : mNoteList) {
                for(PointStruct pointStruct : list) {
                    //Log.d(TAG, "pointStruct.x: " + pointStruct.x + ",pointStruct.y:" + pointStruct.y
                            //+ ",pointStruct.action:" + pointStruct.action);
                    drawPoint(pointStruct);
                }
            }
        } else {
            Log.d(TAG, "mNoteList.size <= 0 ");
        }
    }

    public void changeBackground() {
        mDrawable++;
        Drawable drawable = getResources().getDrawable(mDrawableIDs[mDrawable]);
        Message changeBGMessage = new Message();
        changeBGMessage.what = CHANGE_BACKGROUND;
        changeBGMessage.obj = drawable;
        handler.sendMessage(changeBGMessage);
        if(mDrawable >= 9)
            mDrawable = 0;
    }
}
