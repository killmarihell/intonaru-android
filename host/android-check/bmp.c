#include <android/bitmap.h>
static uint16_t px[400 * 920];
int AndroidBitmap_getInfo(JNIEnv *e, jobject b, AndroidBitmapInfo *i) { i->width = 400; i->height = 860; i->stride = 800; i->format = 4; return 0; }
int AndroidBitmap_lockPixels(JNIEnv *e, jobject b, void **p) { *p = px; return 0; }
int AndroidBitmap_unlockPixels(JNIEnv *e, jobject b) { return 0; }
