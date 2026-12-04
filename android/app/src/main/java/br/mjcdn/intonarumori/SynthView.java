package br.mjcdn.intonarumori;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.RectF;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;

/** Mostra o canvas 400 x H desenhado em C, escalado e centralizado, e manda os toques para o C. */
final class SynthView extends View {
    interface Host { void onFlags(int flags); }

    private static final int W = 400;
    private static final int DOWN = 0, MOVE = 1, UP = 2, CANCEL = 3;   // UI_* do ui.h

    private final Host host;
    private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
    private final Rect src = new Rect();
    private final RectF dst = new RectF();
    private Bitmap bitmap;
    private boolean running;
    private int frameMs = 33;

    private final Runnable tick = new Runnable() {
        @Override public void run() {
            if (!running) return;
            if (bitmap != null) {
                int flags = Native.frame(bitmap, SystemClock.uptimeMillis());
                frameMs = (flags & 32) != 0 ? 66 : 33;
                host.onFlags(flags);
                invalidate();
            }
            postDelayed(this, frameMs);
        }
    };

    SynthView(Context c, Host host) {
        super(c);
        this.host = host;
        setHapticFeedbackEnabled(true);
        setKeepScreenOn(true);
    }

    void startFrames() {
        if (running) return;
        running = true;
        post(tick);
    }

    void stopFrames() {
        running = false;
        removeCallbacks(tick);
    }

    @Override protected void onSizeChanged(int vw, int vh, int ow, int oh) {
        if (vw <= 0 || vh <= 0) return;
        int h = Native.setHeight(Math.round((float) W * vh / vw));
        if (bitmap == null || bitmap.getHeight() != h) bitmap = Bitmap.createBitmap(W, h, Bitmap.Config.RGB_565);
        float scale = Math.min((float) vw / W, (float) vh / h);
        float dw = W * scale, dh = h * scale;
        dst.set((vw - dw) / 2, (vh - dh) / 2, (vw + dw) / 2, (vh + dh) / 2);
        src.set(0, 0, W, h);
    }

    @Override protected void onDraw(Canvas canvas) {
        canvas.drawColor(Color.BLACK);
        if (bitmap != null) canvas.drawBitmap(bitmap, src, dst, paint);
    }

    private void send(MotionEvent e, int index, int phase, long now) {
        if (bitmap == null || dst.width() <= 0) return;
        int x = (int) ((e.getX(index) - dst.left) * W / dst.width());
        int y = (int) ((e.getY(index) - dst.top) * bitmap.getHeight() / dst.height());
        Native.touch(e.getPointerId(index), phase, x, y, now);
    }

    @Override public boolean onTouchEvent(MotionEvent e) {
        long now = SystemClock.uptimeMillis();
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN:
                send(e, e.getActionIndex(), DOWN, now);
                break;
            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < e.getPointerCount(); i++) send(e, i, MOVE, now);
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
                send(e, e.getActionIndex(), UP, now);
                break;
            case MotionEvent.ACTION_CANCEL:
                for (int i = 0; i < e.getPointerCount(); i++) send(e, i, CANCEL, now);
                break;
            default:
                break;
        }
        return true;
    }
}
