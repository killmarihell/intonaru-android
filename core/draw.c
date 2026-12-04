/* Primitivas extraidas do ui.c do 3DS (ver draw.h). */
#include "draw.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

uint16_t mulc(uint16_t c, int f) {        /* escurece uma cor RGB565 (f = 0..255) */
    int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    return (uint16_t)(((r * f / 255) << 11) | ((g * f / 255) << 5) | (b * f / 255));
}
uint16_t rgb3(const uint8_t c[3]) { return RGB(c[0], c[1], c[2]); }

/* ---------------- primitivas ---------------- */
/* VFD / matriz de LED: grade de pontos sobre os paineis graficos. Cada pixel em x%3==2 ou y%3==2 escurece (1.1: ~31% de brilho),
 * o resto fica aceso: o desenho vira uma matriz de lampadas. Opera no RGB565 do framebuffer, sem multiplicacoes. */
void vfd_mask(Surf *s, int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s->w) w = s->w - x;
    if (y + h > s->h) h = s->h - y;
    if (w <= 0 || h <= 0) return;
    for (int i = 0; i < w; i++) {
        uint16_t *p = s->px + (x + i) * s->h + (s->h - y - h);
        int colgap = ((x + i) % 3) == 2;
        for (int j = 0; j < h; j++) {                       /* j = 0 e a linha mais baixa (y + h - 1) */
            int yy = y + h - 1 - j;
            if (colgap || (yy % 3) == 2) { uint16_t c = p[j]; p[j] = (uint16_t)(((c >> 2) & 0x39E7) + ((c >> 4) & 0x0861)); }   /* 1.1: ~31% (antes ~62%) */
        }
    }
}
int inr(R r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

void fillrect(Surf *s, int x, int y, int w, int h, uint16_t c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s->w) w = s->w - x;
    if (y + h > s->h) h = s->h - y;
    if (w <= 0 || h <= 0) return;
    for (int i = 0; i < w; i++) {              /* colunas sao contiguas no 3DS */
        uint16_t *p = s->px + (x + i) * s->h + (s->h - y - h);
        for (int j = 0; j < h; j++) p[j] = c;
    }
}
void rrect(Surf *s, R r, uint16_t c) {   /* retangulo com cantos cortados */
    if (r.w < 4 || r.h < 4) { fillrect(s, r.x, r.y, r.w, r.h, c); return; }
    fillrect(s, r.x + 1, r.y, r.w - 2, r.h, c);
    fillrect(s, r.x, r.y + 1, r.w, r.h - 2, c);
}
void rframe(Surf *s, R r, uint16_t c) {  /* contorno de 1 px com cantos cortados */
    fillrect(s, r.x + 1, r.y, r.w - 2, 1, c); fillrect(s, r.x + 1, r.y + r.h - 1, r.w - 2, 1, c);
    fillrect(s, r.x, r.y + 1, 1, r.h - 2, c); fillrect(s, r.x + r.w - 1, r.y + 1, 1, r.h - 2, c);
}
void disc(Surf *s, int cx, int cy, int r, uint16_t c) {
    for (int dy = -r; dy <= r; dy++) {
        int w = (int)sqrtf((float)(r * r - dy * dy) + 0.5f);
        fillrect(s, cx - w, cy + dy, 2 * w + 1, 1, c);
    }
}
void tri(Surf *s, int cx, int cy, int r, int dir, uint16_t c) {   /* seta: dir -1 esquerda, +1 direita */
    for (int i = 0; i <= r; i++) {
        int x = dir > 0 ? cx - r / 2 + i : cx + r / 2 - i;
        fillrect(s, x, cy - (r - i), 1, 2 * (r - i) + 1, c);
    }
}

/* fonte 5x7 (colunas, bit0 = topo), ASCII 32..90 */
static const uint8_t font[59][5] = {
 {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},
 {0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},
 {0x14,8,0x3E,8,0x14},{8,8,0x3E,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
 {0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
 {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},
 {0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},
 {8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3E},
 {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
 {0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},
 {0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},
 {0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},
 {0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},
 {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}
};
void glyph(Surf *s, int x, int y, int sc, uint16_t c, char ch) {
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch == '_') { fillrect(s, x, y + 7 * sc, 5 * sc, sc, c); return; }
    if (ch < 32 || ch > 90) ch = '?';
    const uint8_t *g = font[ch - 32];
    for (int col = 0; col < 5; col++)
        for (int row = 0; row < 7; row++)
            if (g[col] & (1 << row)) fillrect(s, x + col * sc, y + row * sc, sc, sc, c);
}

/* texto cortado pela largura maxima maxw (px). Se cortou, o ultimo caractere vira '.'. Devolve a largura usada. */
int textfit(Surf *s, int x, int y, int sc, uint16_t c, const char *t, int maxw) {
    int cap = maxw / (6 * sc), n = (int)strlen(t);
    if (cap <= 0) return 0;
    int cut = n > cap;
    int m = cut ? cap : n;
    for (int i = 0; i < m; i++) glyph(s, x + i * 6 * sc, y, sc, c, (cut && i == m - 1) ? '.' : t[i]);
    return m * 6 * sc - sc;
}
int fitw(int sc, const char *t, int maxw) {         /* largura que textfit usaria */
    int cap = maxw / (6 * sc), n = (int)strlen(t);
    if (cap <= 0) return 0;
    return (n > cap ? cap : n) * 6 * sc - sc;
}
void textc(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw) {   /* centralizado em cx */
    int w = fitw(sc, t, maxw);
    textfit(s, cx - w / 2, y, sc, c, t, maxw);
}
void textr(Surf *s, int rx, int y, int sc, uint16_t c, const char *t, int maxw) {   /* alinhado a direita em rx */
    int w = fitw(sc, t, maxw);
    textfit(s, rx - w, y, sc, c, t, maxw);
}
void textbox(Surf *s, R r, int sc, uint16_t c, const char *t) {   /* centro do retangulo */
    textc(s, r.x + r.w / 2, r.y + (r.h - 7 * sc) / 2, sc, c, t, r.w - 4);
}

void button(Surf *s, R r, const char *t, uint16_t bg, uint16_t fg, uint16_t border) {
    rrect(s, r, bg); rframe(s, r, border); textbox(s, r, 1, fg, t);
}

void vumeter(Surf *s, int x, int y, int nseg, int pitch, int segw, int h, float v) {
    int lit = (int)(v * (float)nseg + 0.5f);
    for (int i = 0; i < nseg; i++) {
        uint16_t on = i < nseg * 2 / 3 ? K_GREEN : (i < nseg * 6 / 7 ? K_YELL : K_RED);
        fillrect(s, x + i * pitch, y, segw, h, i < lit ? on : mulc(on, 34));
    }
}
void segbar(Surf *s, int x, int y, int w, int h, float v, uint16_t on) {
    int n = w / 4, lit = (int)(v * (float)n + 0.5f);
    for (int i = 0; i < n; i++) fillrect(s, x + i * 4, y, 3, h, i < lit ? on : mulc(on, 34));
}
void mmss(char *b, size_t n, float secs) {
    int t = (int)secs; snprintf(b, n, "%02d:%02d", t / 60 % 100, t % 60);
}
float clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
