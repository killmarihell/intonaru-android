package br.mjcdn.intonarumori;

import android.graphics.Bitmap;

/** Funcoes em C (app/src/main/cpp/jni.c). */
final class Native {
    static { System.loadLibrary("intonarumori"); }
    static final int BLOCK = 512;      // APP_BLOCK
    static final int RATE = 32728;     // SYN_RATE (taxa do 3DS; o Android reamostra)

    static native void init(String dir, int seed);
    static native int setHeight(int h);
    static native int frame(Bitmap bmp, long now);
    static native void touch(int id, int phase, int x, int y, long now);
    static native boolean back();
    static native void audio(short[] out);
    static native void pump();
    static native void background();
    static native void stop();
    static native void tilt(float x, float y);
    static native String selectedPath();
    static native boolean rename(String name);
}
