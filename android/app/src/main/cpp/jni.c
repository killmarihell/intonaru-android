/* Ponte Java <-> core. Nenhuma logica aqui. Ver Native.java. */
#include <jni.h>
#include <android/bitmap.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "ui.h"

#define FN(ret, name) JNIEXPORT ret JNICALL Java_br_mjcdn_intonarumori_Native_##name

static App app;                              /* grande (aneis de gravacao): estatico, nunca na pilha */
static Ui ui;
static uint16_t fb[UI_W * UI_HMAX];
static int ready;

FN(void, init)(JNIEnv *env, jclass c, jstring dir, jint seed) {
    if (ready) return;                       /* a Activity pode ser recriada; o estado continua */
    const char *d = (*env)->GetStringUTFChars(env, dir, NULL);
    app_init(&app, d, (uint32_t)seed);
    (*env)->ReleaseStringUTFChars(env, dir, d);
    ui_init(&ui);
    ready = 1;
}

FN(jint, setHeight)(JNIEnv *env, jclass c, jint h) { ui_set_height(&ui, h); return ui.h; }

/* desenha um quadro no Bitmap (RGB_565, 400 x H) e devolve os pedidos:
 * bits 0-1 = REQ_*, bit 2 = vibrar, bit 3 = manter tela ligada, bit 4 = usar inclinacao */
FN(jint, frame)(JNIEnv *env, jclass c, jobject bmp, jlong now) {
    AndroidBitmapInfo info; void *px;
    if (AndroidBitmap_getInfo(env, bmp, &info) != ANDROID_BITMAP_RESULT_SUCCESS) return 0;
    if (info.width != UI_W || info.height != (uint32_t)ui.h || info.format != ANDROID_BITMAP_FORMAT_RGB_565) return 0;
    Surf s = { fb, UI_W, ui.h };
    ui_draw(&ui, &app, &s, (long long)now);
    if (AndroidBitmap_lockPixels(env, bmp, &px) != ANDROID_BITMAP_RESULT_SUCCESS) return 0;
    ui_blit(&s, (uint16_t *)px, (int)(info.stride / 2));
    AndroidBitmap_unlockPixels(env, bmp);
    int r = (ui.request & 3) | (ui.haptic && app.vibrate ? 4 : 0) | (app.screen_on ? 8 : 0) | ((app.stickmode & 2) ? 16 : 0)
          | (app.lite ? 32 : 0);             /* bit 5 = LITE (menos quadros) */
    ui.request = REQ_NONE; ui.haptic = 0;
    return r;
}

FN(void, touch)(JNIEnv *env, jclass c, jint id, jint phase, jint x, jint y, jlong now) {
    ui_touch(&ui, &app, id, phase, x, y, (long long)now);
}

FN(jboolean, back)(JNIEnv *env, jclass c) { return ui_back(&ui, &app) ? JNI_TRUE : JNI_FALSE; }

FN(void, audio)(JNIEnv *env, jclass c, jshortArray out) {
    int16_t buf[APP_BLOCK * 2];
    app_audio(&app, buf, APP_BLOCK);
    (*env)->SetShortArrayRegion(env, out, 0, APP_BLOCK * 2, (const jshort *)buf);
}

FN(void, pump)(JNIEnv *env, jclass c) { app_pump(&app); }

FN(void, background)(JNIEnv *env, jclass c) { ui_release_all(&ui, &app); app_background(&app); }

FN(void, stop)(JNIEnv *env, jclass c) { if (app.running) app_toggle_run(&app); app.burst = 0; }

FN(void, tilt)(JNIEnv *env, jclass c, jfloat x, jfloat y) {
    app.tilt_x = x > 1.0f ? 1.0f : (x < -1.0f ? -1.0f : x);
    app.tilt_y = y > 1.0f ? 1.0f : (y < -1.0f ? -1.0f : y);
}

FN(jstring, selectedPath)(JNIEnv *env, jclass c) {
    char p[360];
    return app_selected_path(&app, p, sizeof p) ? (*env)->NewStringUTF(env, p) : NULL;
}

FN(jboolean, rename)(JNIEnv *env, jclass c, jstring name) {
    const char *n = (*env)->GetStringUTFChars(env, name, NULL);
    int ok = app_rename(&app, n);
    (*env)->ReleaseStringUTFChars(env, name, n);
    return ok ? JNI_TRUE : JNI_FALSE;
}
