/* Interface para celular: a mesma linguagem visual do 3DS num canvas VERTICAL de 400 x H.
 * Desenho e toque usam o MESMO layout (ui_layout), para nunca sairem de sincronia. */
#ifndef UI_H
#define UI_H
#include <stdint.h>
#include "surf.h"
#include "draw.h"
#include "app.h"

#define UI_W     400
#define UI_HMIN  760
#define UI_HMAX  920
#define UI_NPTR  10

enum { PG_HSH, PG_CDXH, PG_WAV, PG_SET, PG_COUNT };
enum { UI_DOWN, UI_MOVE, UI_UP, UI_CANCEL };
enum { REQ_NONE, REQ_RENAME, REQ_SHARE };          /* coisas que so o Android sabe fazer */

enum { H_NONE, H_TAB, H_RUN, H_REC, H_PREV, H_NEXT, H_PAD, H_MUTATE, H_SUMMON, H_EDIT,
       H_BURST, H_MUTE, H_STICK, H_VOL, H_GAIN,
       H_MODTILE, H_BACK, H_PSLIDER, H_PPILL, H_PSTEP,
       H_CARD,
       H_FLIST, H_FPLAY, H_FREN, H_FDEL, H_FSHARE, H_WAVVOL,
       H_SSLIDER, H_SPILL };

typedef struct { int kind, arg, arg2; float fx; } UiHit;

typedef struct {
    int h;                       /* altura logica atual */
    int page, sub, module;       /* sub: 0 = tocar, 1 = editar (so HSH) */
    struct { int kind, arg, x0, y0, moved, scroll0; } ptr[UI_NPTR];
    float pad_tx, pad_ty, pad_sx, pad_sy, save_x, save_y; int pad_on;
    int scroll;                  /* lista WAV: rolagem em pixels */
    int del_arm; long long del_t;
    int demon_t, frame;
    int request;                 /* REQ_* pendente */
    int haptic;                  /* 1 = o Android deve vibrar de leve */
    long long intro_t0; int intro;   /* abertura */
    float level;
    float snap[SCOPE_N];
} Ui;

void  ui_init(Ui *u);
void  ui_set_height(Ui *u, int h);                       /* limita a UI_HMIN..UI_HMAX */
void  ui_draw(Ui *u, App *a, Surf *s, long long now_ms);  /* um quadro (30/s); tambem aplica o pad e o AUTO-MUT */
void  ui_touch(Ui *u, App *a, int id, int phase, int x, int y, long long now_ms);
UiHit ui_hit(const Ui *u, const App *a, int x, int y);
int   ui_back(Ui *u, App *a);                            /* botao voltar do Android; 1 = consumido */
void  ui_release_all(Ui *u, App *a);
/* copia o framebuffer (formato 3DS) para um bitmap RGB565 linha a linha; stride em pixels */
void  ui_blit(const Surf *s, uint16_t *dst, int stride);
#endif
