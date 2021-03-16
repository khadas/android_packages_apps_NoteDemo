package com.rockchip.notedemo;

public class PointStruct {
    int x;
    int y;
    int pressedValue;//压力
    int penColor;//颜色
    int penWidth;//宽度
    int action;//类型

    public PointStruct(int x, int y, int pressedValue, int penColor, int penWidth, int action) {
        super();
        this.x = x;
        this.y = y;
        this.pressedValue = pressedValue;
        this.penColor = penColor;
        this.penWidth = penWidth;
        this.action = action;
    }
}
