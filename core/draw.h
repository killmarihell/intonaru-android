/* Primitivas de desenho e paleta VFD, extraidas SEM mudanca do ui.c do 3DS. */
#ifndef DRAW_H
#define DRAW_H
#include <stdint.h>
#include <stddef.h>
#include "surf.h"

#define RGB(r,g,b) ((uint16_t)((((r)>>3)<<11) | (((g)>>2)<<5) | ((b)>>3)))
#define K_BG     RGB(6,3,3)          /* 1.0: preto, vermelho VFD, branco */
#define K_PANEL  RGB(15,6,6)
#define K_PANEL2 RGB(28,10,10)
#define K_GRID   RGB(120,34,36)
#define K_DOT    RGB(22,8,8)
#define K_WHITE  RGB(244,238,236)
#define K_GREY   RGB(190,168,166)       /* 1.1: rotulos mais brancos */
#define K_GREEN  RGB(255,48,48)
#define K_LIME   RGB(255,226,222)
#define K_YELL   RGB(244,238,236)
#define K_AMBER  RGB(255,110,96)
#define K_RED    RGB(255,40,44)

typedef struct { int x, y, w, h; } R;

uint16_t mulc(uint16_t c, int f);
uint16_t rgb3(const uint8_t c[3]);
void vfd_mask(Surf *s, int x, int y, int w, int h);
int inr(R r, int x, int y);
void fillrect(Surf *s, int x, int y, int w, int h, uint16_t c);
void rrect(Surf *s, R r, uint16_t c);
void rframe(Surf *s, R r, uint16_t c);
void disc(Surf *s, int cx, int cy, int r, uint16_t c);
void tri(Surf *s, int cx, int cy, int r, int dir, uint16_t c);
void glyph(Surf *s, int x, int y, int sc, uint16_t c, char ch);
int textfit(Surf *s, int x, int y, int sc, uint16_t c, const char *t, int maxw);
int fitw(int sc, const char *t, int maxw);
void textc(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw);
void textr(Surf *s, int rx, int y, int sc, uint16_t c, const char *t, int maxw);
void textbox(Surf *s, R r, int sc, uint16_t c, const char *t);
void button(Surf *s, R r, const char *t, uint16_t bg, uint16_t fg, uint16_t border);
void vumeter(Surf *s, int x, int y, int nseg, int pitch, int segw, int h, float v);
void segbar(Surf *s, int x, int y, int w, int h, float v, uint16_t on);
void mmss(char *b, size_t n, float secs);
float clamp01(float x);
#endif
