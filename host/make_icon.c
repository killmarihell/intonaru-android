/* Gera a arte do icone com o PROPRIO codigo de desenho do app (sigilo VFD pontilhado).
 * Uso: gcc ... host/make_icon.c core/<todos>.c -lm -o build/make_icon && build/make_icon build
 * Escreve build/icon_bg.ppm (fundo) e build/icon_fg.ppm (sigilo em preto puro = transparente), 144x144.
 * host/make_icon.py transforma isso nos PNGs do Android. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "draw.h"
#include "goetia.h"

#define N 144
static Surf g_s; static int g_t = 2;
static void ln(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (int n = 0; n < 600; n++) {
        fillrect(&g_s, x0 - g_t / 2, y0 - g_t / 2, g_t, g_t, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void dt(int32_t x, int32_t y, int32_t r, uint16_t c) { disc(&g_s, x, y, r < 2 ? 2 : r, c); }

static void bg(Surf *s) {
    fillrect(s, 0, 0, N, N, K_BG);
    for (int g = 12; g < N; g += 12) { fillrect(s, g, 0, 1, N, K_DOT); fillrect(s, 0, g, N, 1, K_DOT); }
}
static void save(const char *p, Surf *s) {
    FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", N, N);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        uint16_t c = s->px[x * N + (N - 1 - y)];
        fputc(((c >> 11) & 31) * 255 / 31, f); fputc(((c >> 5) & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f);
    }
    fclose(f);
}
int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "build"; char p[256];
    static uint16_t pb[N * N], pf[N * N];
    Surf bgs = { pb, N, N }, fgs = { pf, N, N };

    /* FUNDO: grade fraca + "espectro" de ruido (barras vermelhas apagadas, alturas pseudo-aleatorias), tudo sob a mascara VFD */
    bg(&bgs);
    unsigned h = 2463534242u;
    for (int x = 3; x < N - 2; x += 5) {
        h ^= h << 13; h ^= h >> 17; h ^= h << 5;
        int bh = 10 + (int)(h % 58u);                       /* barras de 10 a 67 px, subindo de baixo */
        fillrect(&bgs, x, N - bh, 3, bh, mulc(K_RED, 70));
        fillrect(&bgs, x, N - bh, 3, 2, mulc(K_RED, 150));    /* "pico" mais claro no topo de cada barra */
    }
    vfd_mask(&bgs, 0, 0, N, N);
    snprintf(p, sizeof p, "%s/icon_bg.ppm", dir); save(p, &bgs);

    /* PRIMEIRO PLANO: so o sigilo em fundo preto puro (preto = transparente no python) */
    const goetia_demon_t *d = 0;
    for (int i = 0; i < goetia_count; i++) if (!strcmp(goetia_registry[i].name, "ASMODEUS")) d = &goetia_registry[i];
    if (!d) return 1;
    g_s = fgs;
    g_t = 5; goetia_draw(d, 72, 74, 36, ln, NULL, mulc(K_GREEN, 70), mulc(K_RED, 80));
    g_t = 2; goetia_draw(d, 72, 74, 36, ln, dt, K_WHITE, K_RED);
    vfd_mask(&fgs, 24, 24, 96, 96);
    snprintf(p, sizeof p, "%s/icon_fg.ppm", dir); save(p, &fgs);
    return 0;
}
