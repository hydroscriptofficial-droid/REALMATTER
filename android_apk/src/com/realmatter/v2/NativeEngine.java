package com.realmatter.v2;

import android.content.res.AssetManager;

public final class NativeEngine {
    static {
        System.loadLibrary("realmatter_jni");
    }

    private NativeEngine() {}

    public static native void nativeInit(AssetManager assetManager, int width, int height);
    public static native void nativeStep(float dt);
    public static native void nativeClear();
    public static native void nativeSpawnBrush(int materialId, float x, float y, int radius);
    public static native int nativeGetActiveCount();
    public static native int nativeGetElementCount();
    public static native int nativeGetElementId(int index);
    public static native int nativeGetElementCategory(int index);
    public static native int nativeGetElementColor(int index);
    public static native String nativeGetElementSymbol(int index);
    public static native String nativeGetElementName(int index);
    public static native void nativeRenderPixels(int[] outPixels);
}
