/* Arte vetorial anti-aliased (motor gfx do projeto h1, MIT): osciloscopio, Hz em 7 segmentos e abertura. */
#ifndef ART_H
#define ART_H
#include <stdint.h>
#include "surf.h"

#define ART_BLANK 16           /* sem preset (patch aleatorio) */
#define ART_SCENES 17          /* 0..15 = cores dos presets, 16 = sem preset */

typedef struct {
    const float *scope; int spp;     /* osciloscopio: amostras e passo */
    float level;
    int hz; const char *sub;         /* leitura de 7 segmentos e legenda (onda) */
    const char *title; int idx, total;
    int scene; int frame; int paused;
} ArtDisp;

/* painel 232x132: osciloscopio + Hz + nome do preset */
void art_display(Surf *s, int x, int y, const ArtDisp *d);
/* abertura: desenha um painel 400x240 (top) e um 320x240 (bot) no quadro t (30/s) */
#define ART_INTRO_FRAMES 150
void art_intro(Surf *top, Surf *bot, int t);
void art_accent(int id, uint8_t rgb[3]);
#endif
