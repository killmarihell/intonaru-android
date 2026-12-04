/* INTONARUMORI MOBILE - arte vetorial (so noise) (ver art.h).
 * Usa o motor grafico do h1 (gfx.c, MIT, (c) Jake Handy): framebuffer de intensidade 8 bits com
 * primitivas anti-aliased. Cada elemento e desenhado em 3 passadas (fantasma / halo / nucleo) como
 * os segmentos de um LCD/VFD: os apagados continuam visiveis, os acesos brilham.
 * A cor vem de uma paleta aplicada na hora de apresentar (4 tintas por quadro). */
#include "art.h"
#include "gfx.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define RGB(r,g,b) ((uint16_t)((((r)>>3)<<11) | (((g)>>2)<<5) | ((b)>>3)))
typedef struct { uint8_t r, g, b; } Col;
#define CG {255,48,48}
#define CL {255,176,170}
#define CY {244,238,236}
#define CA {255,110,96}
#define CW {244,238,236}
#define CR {255,40,44}
static const Col acc[ART_SCENES]  = { CG,CG,CG,CL,CG,CL,CG,CG, CG,CG,CL,CG,CL,CG,CL,CG, CG };
static const Col acc2[ART_SCENES] = { CR,CR,CA,CR,CA,CR,CA,CR, CR,CA,CR,CA,CR,CA,CR,CA, CR };
static const Col BG_ART = {6, 3, 3};

/* ---------------- composicao: 4 tintas por quadro ---------------- */
static uint8_t cmp_i[FB_W * FB_H], cmp_k[FB_W * FB_H];     /* intensidade e tinta de cada pixel */
static int reg_w = FB_W, reg_h = FB_H, cur_ink = 0, pend = 0;

static void commit(void) {
    if (!pend) return;
    for (int y = 0; y < reg_h; y++) {
        uint8_t *f = g_fb + y * FB_W, *ci = cmp_i + y * FB_W, *ck = cmp_k + y * FB_W;
        for (int x = 0; x < reg_w; x++) {
            uint8_t a = f[x];
            if (a) { if (a > ci[x]) { ci[x] = a; ck[x] = (uint8_t)cur_ink; } f[x] = 0; }
        }
    }
    pend = 0;
}
static void ink_sel(int i) { if (i != cur_ink) { commit(); cur_ink = i; } }
static void begin_frame(int w, int h) {
    reg_w = w; reg_h = h; cur_ink = 0; pend = 0;
    g_clear(); g_mode(G_MAX); g_dim(1.0f); g_origin(0, 0);
}

typedef uint16_t Lut[4][256];
static void build_lut(Lut lut, const Col *ink) {
    for (int k = 0; k < 4; k++)
        for (int v = 0; v < 256; v++) {
            float f = (float)v / 255.0f, c = f * (2.0f - f) * 0.2f + f * 0.8f;     /* curva suave do fosforo */
            float hot = v > 215 ? (float)(v - 215) / 40.0f * 0.30f : 0.0f;        /* nucleo quase branco */
            int r = BG_ART.r + (int)((ink[k].r - BG_ART.r) * c), g = BG_ART.g + (int)((ink[k].g - BG_ART.g) * c), b = BG_ART.b + (int)((ink[k].b - BG_ART.b) * c);
            r += (int)((255 - r) * hot); g += (int)((255 - g) * hot); b += (int)((255 - b) * hot);
            lut[k][v] = RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
        }
}
/* apresenta a regiao composta; pixels vazios mostram a malha do vidro */
static void present(Surf *s, int dx, int dy, int w, int h, const Lut lut) {
    const uint16_t bg = RGB(BG_ART.r, BG_ART.g, BG_ART.b), mesh = RGB(24, 8, 8);
    for (int x = 0; x < w; x++) {
        int sx = dx + x;
        if ((unsigned)sx >= (unsigned)s->w) continue;
        uint16_t *col = s->px + sx * s->h;
        for (int y = 0; y < h; y++) {
            int sy = dy + y;
            if ((unsigned)sy >= (unsigned)s->h) continue;
            int i = y * FB_W + x; uint8_t v = cmp_i[i];
            col[s->h - 1 - sy] = v ? lut[cmp_k[i]][v] : (((x & 3) == 1 && (y & 3) == 1) ? mesh : bg);
        }
    }
}

#define K(i)                  ink_sel(i)

static uint32_t hsh(uint32_t a, uint32_t b, uint32_t c) {
    uint32_t h = a * 73856093u ^ b * 19349663u ^ c * 83492791u;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
    return h;
}


void art_accent(int id, uint8_t rgb[3]) {
    if (id < 0 || id >= ART_SCENES) id = ART_BLANK;
    rgb[0] = acc[id].r; rgb[1] = acc[id].g; rgb[2] = acc[id].b;
}

/* ---------------- painel do osciloscopio + leituras ---------------- */
static void seg7f(float x, float y, float w, float h, float t, int d) {
    static const uint8_t seg[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    int m = d >= 0 ? seg[d % 10] : 0;
    const float sl = 0.14f, g = t * 0.75f;
    float yy[3] = { y + t * 0.5f, y + h * 0.5f, y + h - t * 0.5f };
    #define PX(px, py) (x + (px) + (h - ((py) - y)) * sl)
    for (int pass = 0; pass < 3; pass++)
        for (int s = 0; s < 7; s++) {
            int lit = (m >> s) & 1;
            float a = pass == 0 ? 0.13f : (pass == 1 ? 0.28f : 1.0f), wd = t * 0.9f + (pass == 1 ? 2.8f : 0.0f);
            if (pass && !lit) continue;
            if (pass == 0 && lit) continue;
            float x0, y0, x1, y1;
            switch (s) {
            case 0: y0 = y1 = yy[0]; x0 = t * 0.5f + g; x1 = w - t * 0.5f - g; break;
            case 1: x0 = x1 = w - t * 0.5f; y0 = yy[0] + g; y1 = yy[1] - g; break;
            case 2: x0 = x1 = w - t * 0.5f; y0 = yy[1] + g; y1 = yy[2] - g; break;
            case 3: y0 = y1 = yy[2]; x0 = t * 0.5f + g; x1 = w - t * 0.5f - g; break;
            case 4: x0 = x1 = t * 0.5f; y0 = yy[1] + g; y1 = yy[2] - g; break;
            case 5: x0 = x1 = t * 0.5f; y0 = yy[0] + g; y1 = yy[1] - g; break;
            default: y0 = y1 = yy[1]; x0 = t * 0.5f + g; x1 = w - t * 0.5f - g; break;
            }
            g_line(PX(x0, y0), y0, PX(x1, y1), y1, wd, a);
        }
    #undef PX
}

void art_display(Surf *s, int x, int y, const ArtDisp *d) {
    int id = d->scene < 0 || d->scene >= ART_SCENES ? ART_BLANK : d->scene;
    Col ink[4] = { acc[id], {246,240,238}, acc2[id], {255,240,234} };   /* 1.1: digitos do Hz em branco quente */
    Lut lut; build_lut(lut, ink);
    begin_frame(232, 132);
    memset(cmp_i, 0, sizeof cmp_i); memset(cmp_k, 0, sizeof cmp_k);
    /* ---- osciloscopio: graticula ---- */
    K(1);
    for (int k = 0; k <= 8; k++) g_line(2.0f + (float)k * 28.5f, 2.0f, 2.0f + (float)k * 28.5f, 72.0f, 1.0f, k == 4 ? 0.20f : 0.08f);
    for (int k = 0; k <= 4; k++) g_line(2.0f, 2.0f + (float)k * 17.5f, 230.0f, 2.0f + (float)k * 17.5f, 1.0f, k == 2 ? 0.20f : 0.08f);
    for (int k = 0; k < 8; k++) for (int j = 0; j < 5; j++) g_disc(2.0f + (float)k * 28.5f + 14.25f, 2.0f + (float)j * 17.5f, 0.7f, 0.22f);
    pend = 1; commit();
    /* ---- forma de onda ---- */
    K(0);
    {
        float xy[2 * 116]; const int N = 114;
        for (int i = 0; i < N; i++) {
            float val = (d->scope && !d->paused) ? d->scope[i * 2 * d->spp] : 0.0f;
            if (val > 1.0f) val = 1.0f; else if (val < -1.0f) val = -1.0f;
            xy[2 * i] = 2.0f + (float)i * (228.0f / (float)(N - 1)); xy[2 * i + 1] = 37.0f - val * 33.0f;
        }
        g_poly(xy, N, 0, 4.2f, 0.20f);     /* brilho vermelho */
        commit();
        K(1);
        g_poly(xy, N, 0, 1.5f, 1.0f);      /* 1.1: traco branco */
    }
    commit();
    K(2); g_line(2.0f, 77.0f, 230.0f, 77.0f, 1.0f, 0.35f); pend = 1; commit();
    /* ---- Hz em 7 segmentos (ambar) ---- */
    K(3);
    {
        int hz = d->hz < 0 ? 0 : (d->hz > 9999 ? 9999 : d->hz);
        int dg[4] = { hz / 1000, (hz / 100) % 10, (hz / 10) % 10, hz % 10 };
        for (int i = 0; i < 4; i++) {
            int lead = (i < 3) && (hz < (i == 0 ? 1000 : (i == 1 ? 100 : 10)));
            seg7f(6.0f + (float)i * 27.0f, 86.0f, 19.0f, 38.0f, 4.0f, lead ? -1 : dg[i]);
        }
        g_text(118.0f, 112.0f, "HZ", 9.0f, 1.2f, 0.95f, 0);
    }
    pend = 1; commit();
    K(1);
    if (d->sub) g_text(118.0f, 86.0f, d->sub, 8.0f, 1.1f, 0.85f, 0);
    commit();
    /* ---- nome do preset ---- */
    K(2);
    {
        char b[16]; snprintf(b, sizeof b, "%02d/%02d", d->idx, d->total);
        if (d->idx > 0) g_text(228.0f, 86.0f, b, 7.0f, 1.0f, 0.75f, 2);
    }
    commit();
    K(0);
    if (d->title) {
        float sz = 14.0f, w = g_text_w(d->title, sz);
        if (w > 82.0f) sz = sz * 82.0f / w;          /* 1.1: nunca chega no "HZ" (que termina perto de x=136) */
        g_text(228.0f, 102.0f, d->title, sz, sz * 0.12f, 1.0f, 2);
        g_line(228.0f - 82.0f, 124.0f, 228.0f, 124.0f, 1.0f, 0.45f);
    }
    pend = 1; commit();
    g_clear();
    present(s, x, y, 232, 132, lut);
}

/* ------------------------------------------------------------------ */
/* ABERTURA: painel VFD de 14 segmentos que escreve o nome em tracos   */
/* (como a assinatura de boot do JIANT FM). 3 s a 30 quadros/s. E a    */
/* unica vez em que o nome aparece: o resto do app nao o repete.       */
/*   0-4 vidro apagado | 5-8 teste de lampadas | 12-51 escrita em     */
/*   tracos + barra | 52-69 legenda, versao, feixe de brilho |         */
/*   70-85 glitch de saida (celulas morrem, linhas rasgam) | 86-89 off */
/* ------------------------------------------------------------------ */
enum { S_A, S_B, S_C, S_D, S_E, S_F, S_G1, S_G2, S_H, S_I, S_J, S_K, S_L, S_M };
#define IN_CELLS 12
#define IN_W 28.0f
#define IN_H 56.0f
#define IN_T 5.2f
#define IN_PITCH 32
#define IN_X0 10
#define IN_Y0 84
#define IN_BAND_Y 52
#define IN_NBAR 48
#define IN_GL  130                 /* quadro em que comeca o glitch de saida (antes disso o nome fica inteiro na tela) */
#define IN_END (IN_GL + 16)        /* fim do glitch; os ultimos quadros ate ART_INTRO_FRAMES ficam apagados */

/* ordem dos tracos de cada letra: I N T O A R U M */
static const int8_t in_ord[8][9] = {
    { S_A, S_I, S_L, S_D, -1 },
    { S_F, S_E, S_H, S_M, S_C, S_B, -1 },
    { S_A, S_I, S_L, -1 },
    { S_A, S_B, S_C, S_D, S_E, S_F, -1 },
    { S_E, S_F, S_A, S_B, S_C, S_G1, S_G2, -1 },
    { S_F, S_E, S_A, S_B, S_G2, S_G1, S_M, -1 },
    { S_F, S_E, S_D, S_C, S_B, -1 },
    { S_E, S_F, S_H, S_J, S_B, S_C, -1 },
};
/* I N T O N A R U M O R I */
static const uint8_t in_txt[IN_CELLS] = { 0, 1, 2, 3, 1, 4, 5, 6, 7, 3, 5, 0 };

static void in_seg_xy(int s, float *x0, float *y0, float *x1, float *y1) {
    const float L = IN_T * 0.5f, R = IN_W - IN_T * 0.5f, T = IN_T * 0.5f, B = IN_H - IN_T * 0.5f;
    const float XM = IN_W * 0.5f, YM = IN_H * 0.5f, G = 3.0f;
    switch (s) {
    case S_A:  *x0 = L + G; *y0 = T; *x1 = R - G; *y1 = T; break;
    case S_B:  *x0 = R; *y0 = T + G; *x1 = R; *y1 = YM - G; break;
    case S_C:  *x0 = R; *y0 = YM + G; *x1 = R; *y1 = B - G; break;
    case S_D:  *x0 = L + G; *y0 = B; *x1 = R - G; *y1 = B; break;
    case S_E:  *x0 = L; *y0 = YM + G; *x1 = L; *y1 = B - G; break;
    case S_F:  *x0 = L; *y0 = T + G; *x1 = L; *y1 = YM - G; break;
    case S_G1: *x0 = L + G; *y0 = YM; *x1 = XM - 2.2f; *y1 = YM; break;
    case S_G2: *x0 = XM + 2.2f; *y0 = YM; *x1 = R - G; *y1 = YM; break;
    case S_H:  *x0 = L + 4.6f; *y0 = T + 5.8f; *x1 = XM - 3.4f; *y1 = YM - 4.2f; break;
    case S_I:  *x0 = XM; *y0 = T + G; *x1 = XM; *y1 = YM - G; break;
    case S_J:  *x0 = R - 4.6f; *y0 = T + 5.8f; *x1 = XM + 3.4f; *y1 = YM - 4.2f; break;
    case S_K:  *x0 = L + 4.6f; *y0 = B - 5.8f; *x1 = XM - 3.4f; *y1 = YM + 4.2f; break;
    case S_L:  *x0 = XM; *y0 = YM + G; *x1 = XM; *y1 = B - G; break;
    default:   *x0 = R - 4.6f; *y0 = B - 5.8f; *x1 = XM + 3.4f; *y1 = YM + 4.2f; break;
    }
}
static void in_seg(int s, float ox, float oy, float a, float extra) {
    float x0, y0, x1, y1; in_seg_xy(s, &x0, &y0, &x1, &y1);
    int diag = s == S_H || s == S_J || s == S_K || s == S_M;
    g_line(ox + x0, oy + y0, ox + x1, oy + y1, (diag ? IN_T * 0.78f : IN_T * 0.9f) + extra, a);
    pend = 1;
}

typedef struct {
    uint16_t lit[IN_CELLS], hot[IN_CELLS];      /* segmentos acesos / recem-acesos (brilho branco) por celula */
    float amp[IN_CELLS]; int dx[IN_CELLS];      /* brilho do nucleo e deslocamento (glitch) */
    int nbar, head;
} InSt;

static void in_state(int t, InSt *st) {
    memset(st, 0, sizeof *st); st->head = -1;
    for (int i = 0; i < IN_CELLS; i++) {
        int g = in_txt[i], full = 0;
        for (int k = 0; in_ord[g][k] >= 0; k++) full |= 1 << in_ord[g][k];
        st->amp[i] = 1.0f;
        if (t >= 5 && t < 9) { st->lit[i] = 0x3FFF; if (t == 5) st->hot[i] = 0x3FFF; }          /* teste de lampadas */
        else if (t >= 12 && t < IN_GL) {
            int s0 = 12 + i * 3, lit = 0, hot = 0;
            for (int k = 0; in_ord[g][k] >= 0; k++) {                                           /* um traco por quadro */
                int lf = s0 + k;
                if (t >= lf) { lit |= 1 << in_ord[g][k]; if (t - lf < 3) hot |= 1 << in_ord[g][k]; }
            }
            {                                                                                   /* feixe de brilho: ida (54-68) e volta (100-114) */
                int beam = -999, cx = IN_X0 + i * IN_PITCH + 14;
                if (t >= 54 && t <= 68) beam = IN_X0 + (t - 54) * 390 / 14;
                else if (t >= 100 && t <= 114) beam = IN_X0 + 390 - (t - 100) * 390 / 14;
                if (beam > -999 && abs(cx - beam) < 26) hot = lit;
            }
            if (t >= 50 && hsh((uint32_t)i, (uint32_t)(t >> 1), 7u) % 19u == 0u) st->amp[i] = 0.45f;   /* tremida do filamento */
            st->lit[i] = (uint16_t)lit; st->hot[i] = (uint16_t)hot;
        } else if (t >= IN_GL && t < IN_END) {                                                         /* celulas morrem em ordem aleatoria */
            int d = IN_GL + 2 + (int)(hsh((uint32_t)i, 3u, 9u) % 12u);
            if (t < d - 2) st->lit[i] = (uint16_t)full;
            else if (t <= d) {
                uint32_t h = hsh((uint32_t)i, (uint32_t)t, 5u);
                st->lit[i] = (uint16_t)((h ^ (h >> 14)) & (uint32_t)full);
                st->hot[i] = (uint16_t)(st->lit[i] & (h >> 7));
                st->dx[i] = (int)(hsh((uint32_t)i, (uint32_t)t, 6u) % 9u) - 4;
                st->amp[i] = 0.85f;
            }
        }
    }
    if (t >= 5 && t < 9) st->nbar = IN_NBAR;
    else if (t >= 12 && t < 54) { st->nbar = (t - 11) * IN_NBAR / 42; st->head = st->nbar - 1; }
    else if (t >= 54 && t < IN_GL) st->nbar = IN_NBAR;
    else if (t >= IN_GL && t < IN_END) st->nbar = IN_NBAR;          /* cada tick morre sozinho (ver in_band) */
}

/* o painel inteiro em coordenadas da tela; g_origin ja desloca para a regiao (rx) */
static void in_band(const InSt *st, int t, int rx) {
    /* tinta 0 (verde): regua, fantasmas, segmentos acesos */
    K(0);
    g_line(6.0f, 74.0f, 394.0f, 74.0f, 1.0f, 0.16f); g_line(6.0f, 148.0f, 394.0f, 148.0f, 1.0f, 0.16f);
    g_line(6.0f, 74.0f, 6.0f, 80.0f, 1.0f, 0.16f); g_line(394.0f, 74.0f, 394.0f, 80.0f, 1.0f, 0.16f);     /* cantos da moldura */
    g_line(6.0f, 148.0f, 6.0f, 142.0f, 1.0f, 0.16f); g_line(394.0f, 148.0f, 394.0f, 142.0f, 1.0f, 0.16f);
    pend = 1;
    for (int i = 0; i < IN_CELLS; i++) {
        float ox = (float)(IN_X0 + i * IN_PITCH);
        if (ox + IN_W < (float)rx || ox > (float)(rx + 232)) continue;
        for (int s = 0; s < 14; s++) in_seg(s, ox, (float)IN_Y0, 0.13f, 0.0f);                 /* fantasma */
        for (int s = 0; s < 14; s++)
            if ((st->lit[i] >> s & 1) && !(st->hot[i] >> s & 1)) {
                if (st->amp[i] > 0.9f) in_seg(s, ox + (float)st->dx[i], (float)IN_Y0, 0.28f, 2.8f);   /* halo */
                in_seg(s, ox + (float)st->dx[i], (float)IN_Y0, st->amp[i], 0.0f);                     /* nucleo */
            }
    }
    /* tinta 3 (ambar): barra de carga e versao */
    K(3);
    for (int k = 0; k < IN_NBAR; k++) {
        float x = (float)(IN_X0 + k * 8);
        int on = k < st->nbar && !(t >= IN_GL && t >= IN_GL + 2 + (int)(hsh((uint32_t)k, 1u, 4u) % 14u)) && k != st->head;
        g_rect(x, 168.0f, 5.0f, 7.0f, 0.13f);
        if (on) { g_rect(x - 1.0f, 167.0f, 7.0f, 9.0f, 0.28f); g_rect(x, 168.0f, 5.0f, 7.0f, 1.0f); }
        pend = 1;
    }
    float ta = (t < 58 && (t & 1)) ? 0.35f : 0.95f;
    if (t >= 52 && t < IN_GL + 12 && !(t >= IN_GL + 6 && (hsh((uint32_t)t, 1u, 1u) & 1u))) { g_text(390.0f, 60.0f, "MOBILE", 9.0f, 1.1f, ta, 2); pend = 1; }
    /* tinta 1 (branco): tracos recem-acesos e a cabeca da barra */
    K(1);
    for (int i = 0; i < IN_CELLS; i++) {
        float ox = (float)(IN_X0 + i * IN_PITCH);
        if (ox + IN_W < (float)rx || ox > (float)(rx + 232)) continue;
        for (int s = 0; s < 14; s++)
            if (st->hot[i] >> s & 1 && st->lit[i] >> s & 1) {
                in_seg(s, ox + (float)st->dx[i], (float)IN_Y0, 0.30f, 2.8f);
                in_seg(s, ox + (float)st->dx[i], (float)IN_Y0, 1.0f, 0.0f);
            }
    }
    if (t >= 58 && t < IN_GL + 12 && !(t >= IN_GL + 6 && (hsh((uint32_t)t, 3u, 1u) & 1u))) {      /* credito: digita 1 letra a cada 2 quadros */
        int n = (t - 58) / 2 + 1; if (n > 13) n = 13;
        char cb[14]; memcpy(cb, "MADE BY MJCDN", (size_t)n); cb[n] = 0;
        g_text(10.0f, 60.0f, cb, 9.0f, 1.1f, 0.95f, 0); pend = 1;
    }
    if (st->head >= 0) { float x = (float)(IN_X0 + st->head * 8); g_rect(x - 1.0f, 167.0f, 7.0f, 9.0f, 0.30f); g_rect(x, 168.0f, 5.0f, 7.0f, 1.0f); pend = 1; }
    /* tinta 2 (amarelo): legenda */
    K(2);
    if (t >= 52 && t < IN_GL + 12 && !(t >= IN_GL + 6 && (hsh((uint32_t)t, 2u, 1u) & 1u))) { g_text(200.0f, 154.0f, "NOISE INSTRUMENT", 8.0f, 1.0f, ta, 1); pend = 1; }
    commit();
}

/* nivel (0..20) da coluna c do medidor da tela de baixo */
static int in_lvl(int c, int t) {
    if (t >= 5 && t < 9) return 20;
    if (t < 12 || t >= IN_END) return 0;
    float env = t < 50 ? 0.25f + 0.65f * (float)(t - 12) / 38.0f : (t < IN_GL ? 0.90f - 0.35f * (float)(t - 50) / (float)(IN_GL - 50) : 0.55f);
    float sp = fabsf(sinf((float)c * 0.9f + (float)t * 0.35f) * sinf((float)c * 0.37f - (float)t * 0.21f));
    float v = env * (0.30f + 0.70f * sp) + 0.10f * (float)(hsh((uint32_t)c, (uint32_t)t, 3u) & 255u) / 255.0f;
    int n = (int)(v * 20.0f + 0.5f);
    if (t >= IN_GL && t >= IN_GL + 2 + (int)(hsh((uint32_t)c, 5u, 2u) % 13u)) return 0;
    return n > 20 ? 20 : n;
}

static void glass(Surf *s, int x0, int y0, int w, int h) {         /* vidro apagado: fundo + malha */
    const uint16_t bg = RGB(BG_ART.r, BG_ART.g, BG_ART.b), mesh = RGB(24, 8, 8);
    for (int x = x0; x < x0 + w && x < s->w; x++) {
        uint16_t *col = s->px + x * s->h;
        for (int y = y0; y < y0 + h && y < s->h; y++) col[s->h - 1 - y] = ((x & 3) == 1 && (y & 3) == 1) ? mesh : bg;
    }
}

/* apresenta so as colunas [xa, xb) da regiao; tear[y] = deslocamento horizontal da linha y (glitch) */
static void present_cols(Surf *s, int dx, int dy, int w, int h, int xa, int xb, const Lut lut, const int8_t *tear) {
    const uint16_t bg = RGB(BG_ART.r, BG_ART.g, BG_ART.b), mesh = RGB(24, 8, 8);
    for (int x = xa; x < xb; x++) {
        int sx = dx + x;
        if ((unsigned)sx >= (unsigned)s->w) continue;
        uint16_t *col = s->px + sx * s->h;
        for (int y = 0; y < h; y++) {
            int sy = dy + y;
            if ((unsigned)sy >= (unsigned)s->h) continue;
            int xs = tear ? x - tear[y] : x;
            uint8_t v = (xs >= 0 && xs < w) ? cmp_i[y * FB_W + xs] : 0;
            col[s->h - 1 - sy] = v ? lut[cmp_k[y * FB_W + xs]][v] : (((sx & 3) == 1 && (sy & 3) == 1) ? mesh : bg);
        }
    }
}

void art_intro(Surf *top, Surf *bot, int t) {
    static Lut lut; static int lut_ok, bot_ok;
    if (!lut_ok) { const Col ink[4] = { CG, CW, CY, CA }; build_lut(lut, ink); lut_ok = 1; }
    if (t < 0) t = 0;
    int on = t >= 4 && t < IN_END;
    glass(top, 0, 0, 400, 240);                          /* a tela de cima tem 2 buffers: repinta tudo */
    if (on) {
        InSt st; in_state(t, &st);
        for (int half = 0; half < 2; half++) {
            int rx = half ? 168 : 0;
            begin_frame(232, 132);
            memset(cmp_i, 0, sizeof cmp_i); memset(cmp_k, 0, sizeof cmp_k);
            g_origin((float)-rx, (float)-IN_BAND_Y);
            in_band(&st, t, rx);
            int8_t tear[132];
            for (int y = 0; y < 132; y++) {
                tear[y] = 0;
                if (t >= IN_GL + 4 && t < IN_END) {
                    uint32_t h = hsh((uint32_t)((IN_BAND_Y + y) / 5), (uint32_t)t, 11u);
                    if (h % 100u < (uint32_t)(20 + (t - IN_GL - 4) * 3)) tear[y] = (int8_t)((int)((h >> 9) % 29u) - 14);
                }
            }
            present_cols(top, rx, IN_BAND_Y, 232, 132, half ? 200 - rx : 0, half ? 232 : 200 - rx, lut, tear);
            g_origin(0, 0); g_clear();
        }
    }
    /* tela de baixo: medidor de 16 colunas x 20 segmentos que reage como um analisador */
    if (!bot_ok) { glass(bot, 0, 0, 320, 240); bot_ok = 1; }
    if (on) {
        begin_frame(224, 120);
        memset(cmp_i, 0, sizeof cmp_i); memset(cmp_k, 0, sizeof cmp_k);
        g_origin(-48.0f, -60.0f);
        static const int j0[3] = { 0, 14, 17 }, j1[3] = { 14, 17, 20 }, ik[3] = { 0, 2, 3 };
        for (int g = 0; g < 3; g++) {
            K(ik[g]);
            for (int c = 0; c < 16; c++) {
                int lv = in_lvl(c, t);
                float x = (float)(48 + c * 14);
                for (int j = j0[g]; j < j1[g]; j++) {
                    float y = (float)(60 + (19 - j) * 6);
                    if (j < lv) { g_rect(x - 1.2f, y - 1.2f, 14.4f, 6.4f, 0.28f); g_rect(x, y, 12.0f, 4.0f, 1.0f); }
                    else g_rect(x, y, 12.0f, 4.0f, 0.13f);
                    pend = 1;
                }
            }
        }
        commit();
        present_cols(bot, 48, 60, 224, 120, 0, 224, lut, NULL);
        g_origin(0, 0); g_clear();
    } else glass(bot, 48, 60, 224, 120);
}
