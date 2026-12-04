/* INTONARUMORI MOBILE - interface (porte do ui.c do 3DS para tela vertical). Ver ui.h. */
#include "ui.h"
#include "goetia.h"
#include "art.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* ---------------- layout (compartilhado por desenho e toque) ---------------- */
#define TAB_Y   25
#define TAB_H   36
#define TOP_Y   66                       /* inicio do conteudo */
#define B(u)    ((u)->h - 72)            /* fim do conteudo; abaixo dele fica o transporte */

static R r_tab(int i)            { R r = { 2 + i * 99, TAB_Y, 97, TAB_H }; return r; }
static R r_run(const Ui *u)      { R r = { 6, u->h - 64, 264, 58 }; return r; }
static R r_rec(const Ui *u)      { R r = { 276, u->h - 64, 118, 58 }; return r; }

/* HSH: tocar */
static R r_prev(void)            { R r = { 6, 264, 70, 44 }; return r; }
static R r_pname(void)           { R r = { 80, 264, 240, 44 }; return r; }
static R r_next(void)            { R r = { 324, 264, 70, 44 }; return r; }
static R r_gain(const Ui *u)     { R r = { 4, B(u) - 38, 392, 36 }; return r; }
static R r_vol(const Ui *u)      { R r = { 4, B(u) - 76, 392, 36 }; return r; }
static R r_burst(const Ui *u)    { R r = { 6, B(u) - 176, 138, 96 }; return r; }
static R r_stick(const Ui *u)    { R r = { 150, B(u) - 176, 100, 96 }; return r; }
static R r_mute(const Ui *u)     { R r = { 256, B(u) - 176, 138, 96 }; return r; }
static R r_act(const Ui *u, int i) { R r = { 6 + i * 131, B(u) - 222, 126, 42 }; return r; }   /* MUTATE, SUMMON, EDIT */
static R r_pad(const Ui *u)      { R r = { 6, 314, 388, B(u) - 228 - 314 }; return r; }
#define SL_X 96                          /* trilho dos sliders grandes */
#define SL_W 240

/* HSH: editar */
static R r_mtile(int i)          { R r = { 4 + i * 66, 206, 63, 36 }; return r; }   /* 5 modulos + voltar */
static int  erow_h(const Ui *u)  { int h = (B(u) - 262) / 7; return h > 66 ? 66 : h; }
static R r_erow(const Ui *u, int i) { R r = { 4, 262 + i * erow_h(u), 392, erow_h(u) - 3 }; return r; }
#define ES_X 14
#define ES_W 372
static R c_ctl(R row)            { R r = { row.x + 6, row.y + 22, row.w - 12, row.h - 24 }; return r; }
static R c_pill(R row, int n, int i) { R c = c_ctl(row); int w = (c.w - (n - 1) * 4) / n; R r = { c.x + i * (w + 4), c.y, w, c.h }; return r; }
static R c_step(R row, int dir)  { R c = c_ctl(row); R r = { dir < 0 ? c.x : c.x + c.w - 70, c.y, 70, c.h }; return r; }

/* CDX-H: os 30 cards na mesma grade 6 x 5 do 3DS */
static int  card_h(const Ui *u)  { int h = (B(u) - TOP_Y) / 5; return h > 140 ? 140 : h; }
static R r_card(const Ui *u, int i) {
    int y0 = TOP_Y + (B(u) - TOP_Y - 5 * card_h(u)) / 2;
    R r = { 7 + (i % 6) * 65, y0 + (i / 6) * card_h(u), 61, card_h(u) - 4 }; return r;   /* folga de 4 px entre cards (coluna e linha); margem 7 dos dois lados */
}

/* WAV */
#define FROW_H 38
static R r_flist(const Ui *u)    { R r = { 4, 88, 392, B(u) - 108 - 88 }; return r; }
static R r_fbtn(const Ui *u, int i) { R r = { 6 + i * 98, B(u) - 100, 94, 52 }; return r; }   /* PLAY, RENAME, DELETE, SHARE */
static R r_wavvol(const Ui *u)   { R r = { 4, B(u) - 40, 392, 36 }; return r; }

/* SET */
#define SET_N 10
enum { S_SMOOTH, S_SPRING, S_LITE, S_STICK, S_LATCH, S_AUTOMUT, S_DAMAGE, S_CHAR, S_SCREEN, S_VIBRA };
static const char *const set_nm[SET_N] = { "SMOOTH", "SPRING", "LITE", "STICK", "BURST/MUTE", "AUTO MUT", "DAMAGE", "DMG CHAR", "SCREEN ON", "VIBRATE" };
static const int set_n[SET_N] = { 0, 2, 2, 4, 2, 4, 0, 0, 2, 2 };       /* 0 = slider */
static const char *const set_op[SET_N][4] = { {0}, {"OFF","ON"}, {"OFF","ON"}, {"OFF","TOUCH","TILT","BOTH"}, {"HOLD","LATCH"},
                                             {"OFF","10 S","20 S","40 S"}, {0}, {0}, {"OFF","ON"}, {"OFF","ON"} };
static int  srow_h(const Ui *u)  { int h = (B(u) - TOP_Y - 26) / SET_N; return h > 66 ? 66 : h; }
static R r_srow(const Ui *u, int i) { R r = { 4, TOP_Y + i * srow_h(u), 392, srow_h(u) - 4 }; return r; }
#define SS_X 118
#define SS_W 214
static R s_pill(R row, int n, int i) { int w = (274 - (n - 1) * 4) / n; R r = { 118 + i * (w + 4), row.y + 4, w, row.h - 8 }; return r; }

static float *set_float(App *a, int i) { return i == S_SMOOTH ? &a->smooth : (i == S_DAMAGE ? &a->damage : &a->dmgchar); }
static int *set_int(App *a, int i) {
    switch (i) {
    case S_SPRING: return &a->spring;  case S_LITE: return &a->lite;      case S_STICK: return &a->stickmode;
    case S_LATCH: return &a->latch;    case S_AUTOMUT: return &a->automut;
    case S_SCREEN: return &a->screen_on; default: return &a->vibrate;
    }
}

/* ---------------- basico ---------------- */
void ui_init(Ui *u) { memset(u, 0, sizeof *u); u->h = UI_HMIN; u->intro = 1; u->intro_t0 = -1; }
void ui_set_height(Ui *u, int h) { u->h = h < UI_HMIN ? UI_HMIN : (h > UI_HMAX ? UI_HMAX : h); }


/* ---------------- toque: onde ---------------- */
static UiHit mk(int kind, int arg) { UiHit h = { kind, arg, 0, 0.0f }; return h; }
static UiHit mkx(int kind, int arg, int x, int x0, int w) { UiHit h = mk(kind, arg); h.fx = clamp01((float)(x - x0) / (float)w); return h; }

UiHit ui_hit(const Ui *u, const App *a, int x, int y) {
    for (int i = 0; i < PG_COUNT; i++) if (inr(r_tab(i), x, y)) return mk(H_TAB, i);
    if (inr(r_run(u), x, y)) return mk(H_RUN, 0);
    if (inr(r_rec(u), x, y)) return mk(H_REC, 0);
    switch (u->page) {
    case PG_HSH:
        if (!u->sub) {
            if (inr(r_prev(), x, y)) return mk(H_PREV, 0);
            if (inr(r_next(), x, y)) return mk(H_NEXT, 0);
            if (inr(r_pad(u), x, y)) return mk(H_PAD, 0);
            if (inr(r_act(u, 0), x, y)) return mk(H_MUTATE, 0);
            if (inr(r_act(u, 1), x, y)) return mk(H_SUMMON, 0);
            if (inr(r_act(u, 2), x, y)) return mk(H_EDIT, 0);
            if (inr(r_burst(u), x, y)) return mk(H_BURST, 0);
            if (inr(r_mute(u), x, y)) return mk(H_MUTE, 0);
            if ((a->stickmode & 1) && inr(r_stick(u), x, y)) return mk(H_STICK, 0);
            if (inr(r_vol(u), x, y)) return mkx(H_VOL, 0, x, SL_X, SL_W);
            if (inr(r_gain(u), x, y)) return mkx(H_GAIN, 0, x, SL_X, SL_W);
        } else {
            for (int i = 0; i < N_MODULES; i++) if (inr(r_mtile(i), x, y)) return mk(H_MODTILE, i);
            if (inr(r_mtile(N_MODULES), x, y)) return mk(H_BACK, 0);
            const Module *m = &modules[u->module];
            for (int i = 0; i < m->count; i++) {
                R row = r_erow(u, i); if (!inr(row, x, y)) continue;
                int id = m->first + i, n = param_discrete(id);
                if (n == 0) return mkx(H_PSLIDER, id, x, ES_X, ES_W);
                if (n <= 4) { for (int k = 0; k < n; k++) if (inr(c_pill(row, n, k), x, y)) { UiHit h = mk(H_PPILL, id); h.arg2 = k; return h; } }
                else {
                    if (inr(c_step(row, -1), x, y)) { UiHit h = mk(H_PSTEP, id); h.arg2 = -1; return h; }
                    if (inr(c_step(row, 1), x, y)) { UiHit h = mk(H_PSTEP, id); h.arg2 = 1; return h; }
                }
            }
        }
        break;
    case PG_CDXH:
        for (int i = 0; i < APP_NCARDS; i++) if (inr(r_card(u, i), x, y)) return mk(H_CARD, i);
        break;
    case PG_WAV:
        if (inr(r_flist(u), x, y)) {
            int k = (y - r_flist(u).y + u->scroll) / FROW_H;
            return mk(H_FLIST, k < a->nfiles ? k : -1);
        }
        if (inr(r_fbtn(u, 0), x, y)) return mk(H_FPLAY, 0);
        if (inr(r_fbtn(u, 1), x, y)) return mk(H_FREN, 0);
        if (inr(r_fbtn(u, 2), x, y)) return mk(H_FDEL, 0);
        if (inr(r_fbtn(u, 3), x, y)) return mk(H_FSHARE, 0);
        if (inr(r_wavvol(u), x, y)) return mkx(H_WAVVOL, 0, x, SL_X, SL_W);
        break;
    case PG_SET:
        for (int i = 0; i < SET_N; i++) {
            R row = r_srow(u, i); if (!inr(row, x, y)) continue;
            if (set_n[i] == 0) { if (x >= SS_X - 12) return mkx(H_SSLIDER, i, x, SS_X, SS_W); }
            else for (int k = 0; k < set_n[i]; k++) if (inr(s_pill(row, set_n[i], k), x, y)) { UiHit h = mk(H_SPILL, i); h.arg2 = k; return h; }
        }
        break;
    }
    return mk(H_NONE, 0);
}

/* ---------------- toque: o que faz ---------------- */
static int held(const Ui *u, int kind) { for (int i = 0; i < UI_NPTR; i++) if (u->ptr[i].kind == kind) return 1; return 0; }

static void pad_target(Ui *u, int x, int y) {
    R p = r_pad(u);
    u->pad_tx = clamp01((float)(x - p.x) / (float)(p.w - 1));
    u->pad_ty = clamp01(1.0f - (float)(y - p.y) / (float)(p.h - 1));
}
static void pad_apply(Ui *u, App *a) {
    a->patch[a->xid] = u->pad_sx; a->patch[a->yid] = u->pad_sy; a->modified = 1;
}
static void stick_set(Ui *u, App *a, int x, int y) {
    R r = r_stick(u);
    float fx = (float)(x - (r.x + r.w / 2)) / 44.0f, fy = (float)((r.y + r.h / 2) - y) / 44.0f;
    a->stick_x = fx > 1 ? 1 : (fx < -1 ? -1 : fx); a->stick_y = fy > 1 ? 1 : (fy < -1 ? -1 : fy);
    app_analog(a);
}

static void release(Ui *u, App *a, int id) {
    int kind = u->ptr[id].kind;
    u->ptr[id].kind = H_NONE;
    if (kind == H_PAD && !held(u, H_PAD)) {
        u->pad_on = 0;
        if (a->spring) { a->patch[a->xid] = u->save_x; a->patch[a->yid] = u->save_y; }
    }
    if (kind == H_STICK && !held(u, H_STICK)) { a->stick_x = a->stick_y = 0; app_analog(a); }
    if (kind == H_BURST && !a->latch) a->burst = held(u, H_BURST);
    if (kind == H_MUTE && !a->latch) a->mute = held(u, H_MUTE);
}

void ui_release_all(Ui *u, App *a) {
    for (int i = 0; i < UI_NPTR; i++) if (u->ptr[i].kind != H_NONE) release(u, a, i);
}

static void go_page(Ui *u, App *a, int page) {
    ui_release_all(u, a);
    if (page == u->page) { if (page == PG_HSH) u->sub ^= 1; return; }
    if (u->page == PG_SET) app_save_settings(a);
    u->page = page; u->del_arm = 0;
    if (page != PG_HSH) { a->burst = 0; a->mute = 0; }         /* nao deixa BURST/MUTE travados fora da tela deles */
    if (page == PG_WAV) { app_refresh_files(a); u->scroll = 0; }
}

static int max_scroll(const Ui *u, const App *a) { int m = a->nfiles * FROW_H - r_flist(u).h; return m > 0 ? m : 0; }

void ui_touch(Ui *u, App *a, int id, int phase, int x, int y, long long now) {
    if (id < 0 || id >= UI_NPTR) return;
    if (u->intro) {                                            /* um toque pula a abertura (depois de 0,4 s) */
        if (phase == UI_DOWN && u->intro_t0 >= 0 && now - u->intro_t0 > 400) u->intro = 0;
        return;
    }
    if (phase == UI_UP || phase == UI_CANCEL) {
        if (phase == UI_UP && u->ptr[id].kind == H_FLIST && !u->ptr[id].moved && u->ptr[id].arg >= 0) { a->fsel = u->ptr[id].arg; u->del_arm = 0; }
        release(u, a, id);
        return;
    }
    if (phase == UI_MOVE) {
        int pct;
        switch (u->ptr[id].kind) {
        case H_PAD: pad_target(u, x, y); break;
        case H_STICK: stick_set(u, a, x, y); break;
        case H_VOL: a->patch[P_VOL] = clamp01((float)(x - SL_X) / SL_W); break;
        case H_GAIN: a->gain = clamp01((float)(x - SL_X) / SL_W); pct = (int)(a->gain * 200.0f); if (pct > 95 && pct < 105) a->gain = 0.5f; break;
        case H_WAVVOL: a->wavvol = clamp01((float)(x - SL_X) / SL_W); break;
        case H_PSLIDER: a->patch[u->ptr[id].arg] = clamp01((float)(x - ES_X) / ES_W); a->modified = 1; break;
        case H_SSLIDER: *set_float(a, u->ptr[id].arg) = clamp01((float)(x - SS_X) / SS_W); break;
        case H_FLIST: {
            int d = u->ptr[id].y0 - y;
            if (d > 8 || d < -8) u->ptr[id].moved = 1;
            if (u->ptr[id].moved) {
                int sc = u->ptr[id].scroll0 + d, m = max_scroll(u, a);
                u->scroll = sc < 0 ? 0 : (sc > m ? m : sc);
            }
        } break;
        default: break;
        }
        return;
    }
    /* ---- UI_DOWN ---- */
    if (u->ptr[id].kind != H_NONE) release(u, a, id);
    UiHit h = ui_hit(u, a, x, y);
    u->ptr[id].kind = h.kind; u->ptr[id].arg = h.arg; u->ptr[id].x0 = x; u->ptr[id].y0 = y; u->ptr[id].moved = 0; u->ptr[id].scroll0 = u->scroll;
    if (h.kind != H_FDEL && h.kind != H_NONE) u->del_arm = 0;
    switch (h.kind) {
    case H_TAB: go_page(u, a, h.arg); u->haptic = 1; break;
    case H_RUN: app_toggle_run(a); u->haptic = 1; break;
    case H_REC: if (app_rec_toggle(a) != 0) a->rec.error = 1; u->haptic = 1; break;
    case H_PREV: app_step_card(a, -1); u->demon_t = 45; u->haptic = 1; break;
    case H_NEXT: app_step_card(a, 1); u->demon_t = 45; u->haptic = 1; break;
    case H_MUTATE: app_mutate(a); u->haptic = 1; break;
    case H_SUMMON: app_summon(a); u->demon_t = 45; u->haptic = 1; break;
    case H_EDIT: ui_release_all(u, a); u->sub = 1; u->haptic = 1; break;
    case H_BACK: ui_release_all(u, a); u->sub = 0; u->haptic = 1; break;
    case H_PAD:
        pad_target(u, x, y); u->pad_sx = u->pad_tx; u->pad_sy = u->pad_ty;
        if (!u->pad_on) { u->save_x = a->patch[a->xid]; u->save_y = a->patch[a->yid]; }
        u->pad_on = 1; pad_apply(u, a); break;
    case H_BURST: a->burst = a->latch ? !a->burst : 1; u->haptic = 1; break;
    case H_MUTE: a->mute = a->latch ? !a->mute : 1; u->haptic = 1; break;
    case H_STICK: stick_set(u, a, x, y); break;
    case H_VOL: a->patch[P_VOL] = h.fx; break;
    case H_GAIN: a->gain = h.fx; if (h.fx > 0.475f && h.fx < 0.525f) a->gain = 0.5f; break;   /* encaixa em 100% */
    case H_WAVVOL: a->wavvol = h.fx; break;
    case H_MODTILE: u->module = h.arg; break;
    case H_PSLIDER: a->patch[h.arg] = h.fx; a->modified = 1; break;
    case H_PPILL: a->patch[h.arg] = ((float)h.arg2 + 0.5f) / (float)param_discrete(h.arg); a->modified = 1; u->haptic = 1; break;
    case H_PSTEP: param_adjust(a->patch, h.arg, h.arg2, 0.0f); a->modified = 1; u->haptic = 1; break;
    case H_CARD:                                               /* como no 3DS: escolher um demonio ja liga o som */
        app_load_card(a, h.arg); u->demon_t = 45; if (!a->running) app_toggle_run(a); u->haptic = 1; break;
    case H_FPLAY: app_play_toggle(a); u->haptic = 1; break;
    case H_FREN: { char p[360]; if (app_selected_path(a, p, sizeof p)) u->request = REQ_RENAME; } break;
    case H_FSHARE: { char p[360]; if (app_selected_path(a, p, sizeof p)) u->request = REQ_SHARE; } break;
    case H_FDEL:
        if (!a->nfiles) break;
        if (!u->del_arm) { u->del_arm = 1; u->del_t = now; }
        else { app_delete(a); u->del_arm = 0; if (u->scroll > max_scroll(u, a)) u->scroll = max_scroll(u, a); }
        u->haptic = 1; break;
    case H_SSLIDER: *set_float(a, h.arg) = h.fx; break;
    case H_SPILL:
        *set_int(a, h.arg) = h.arg2; u->haptic = 1;
        if (h.arg == S_STICK) { a->stick_x = a->stick_y = a->tilt_x = a->tilt_y = 0; app_analog(a); }
        if (h.arg == S_LATCH) { a->burst = 0; a->mute = 0; }
        break;
    default: break;
    }
}

int ui_back(Ui *u, App *a) {
    if (u->intro) { u->intro = 0; return 1; }
    if (u->page == PG_HSH && u->sub) { ui_release_all(u, a); u->sub = 0; return 1; }
    if (u->page != PG_HSH) { go_page(u, a, PG_HSH); return 1; }
    return 0;
}

/* ---------------- desenho ---------------- */
static Surf *g_ls; static int g_lt = 2;
static void ls_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (int n = 0; n < 400; n++) {
        fillrect(g_ls, x0 - g_lt / 2, y0 - g_lt / 2, g_lt, g_lt, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void ls_dot(int32_t x, int32_t y, int32_t r, uint16_t c) { disc(g_ls, x, y, r < 2 ? 2 : r, c); }

static int scene_demon(const App *a) {
    if (a->demon >= 0) return a->demon % goetia_count;
    return a->preset >= 0 ? preset_demon(a->preset) : 0;
}
static void title_of(const App *a, char *b, size_t n) {
    if (a->card >= 0) app_card_name(a->card, b, n);
    else snprintf(b, n, "%s", goetia_registry[scene_demon(a)].name);
}

/* quadro esquerdo: o sigilo (igual a tela de cima do 3DS) */
static void draw_demon(Ui *u, const App *a, Surf *s) {
    const goetia_demon_t *d = &goetia_registry[scene_demon(a)];
    float lv = a->running ? u->level : 0.0f; if (lv > 1.0f) lv = 1.0f;
    int fl = 150 + (int)(105.0f * lv), jx = 0, jy = 0, oy = TOP_Y - 24;
    if (lv > 0.6f) { jx = (int)((u->frame * 7u) % 3u) - 1; jy = (int)((u->frame * 5u) % 3u) - 1; }
    int sc = 40 + (int)(10.0f * lv);
    for (int g = 1; g < 4; g++) { fillrect(s, 8 + g * 33, 26 + oy, 1, 132, K_DOT); fillrect(s, 8, 26 + g * 33 + oy, 132, 1, K_DOT); }
    g_ls = s;
    g_lt = 5; goetia_draw(d, 74 + jx, 88 + jy + oy, sc, ls_line, NULL, mulc(K_GREEN, 40), mulc(K_RED, 50));
    g_lt = 2; goetia_draw(d, 74 + jx, 88 + jy + oy, sc, ls_line, ls_dot, mulc(K_WHITE, fl), mulc(K_RED, fl));
    if (!a->lite && u->demon_t > 38) {
        for (int i = 0; i < 7; i++) {
            unsigned h = (unsigned)(u->demon_t * 37 + i * 101) * 2654435761u;
            int y = 40 + (int)((h >> 8) % 100u), x = 8 + (int)((h >> 16) % 60u), w = 24 + (int)((h >> 24) % 48u);
            fillrect(s, x, y + oy, w, 1 + (int)(h % 4u), (i & 1) ? K_BG : mulc(K_RED, 150));
        }
    }
    textc(s, 74, 28 + oy, 1, K_WHITE, d->name, 128);
    textc(s, 74, 148 + oy, 1, K_RED, goetia_rank_name[d->rank % GOETIA_RANK_COUNT], 128);
}

static void card_box(Surf *s, R r, const char *label, const char *val, float v01, uint16_t col) {
    rrect(s, r, K_PANEL); rframe(s, r, K_GRID);
    textfit(s, r.x + 5, r.y + 5, 1, K_GREY, label, r.w - 10);
    int sc = (int)strlen(val) * 12 <= r.w - 10 ? 2 : 1;
    textfit(s, r.x + 5, r.y + 15 + (sc == 1 ? 3 : 0), sc, K_WHITE, val, r.w - 10);
    segbar(s, r.x + 5, r.y + r.h - 9, r.w - 10, 4, v01, col);
}

/* a antiga tela de cima: sigilo + osciloscopio/Hz */
static void draw_scope(Ui *u, App *a, Surf *s) {
    int scene = a->preset < 0 ? ART_BLANK : preset_sound(a->preset);
    uint8_t rgb[3]; art_accent(scene, rgb); uint16_t ac = rgb3(rgb);
    fillrect(s, 6, TOP_Y, 136, 136, mulc(ac, 90)); fillrect(s, 7, TOP_Y + 1, 134, 134, K_BG);
    draw_demon(u, a, s);
    fillrect(s, 155, TOP_Y, 239, 136, mulc(ac, 90)); fillrect(s, 156, TOP_Y + 1, 237, 134, K_BG);

    unsigned w = (unsigned)a->synth.scope_w;
    for (int i = 0; i < SCOPE_N; i++) u->snap[i] = a->synth.scope[(w - SCOPE_N + (unsigned)i) & (SCOPE_N - 1)];
    int trig = 0; for (int i = 0; i < 1024; i++) if (u->snap[i] < 0.0f && u->snap[i + 1] >= 0.0f) { trig = i; break; }
    ArtDisp d; memset(&d, 0, sizeof d);
    d.scope = u->snap + trig; d.spp = param_hz(a->patch[P_PITCH]) > 600.0f ? 1 : 2;
    d.level = u->level; d.scene = scene; d.frame = u->frame; d.paused = !a->running;
    d.hz = (int)(param_hz(a->patch[P_PITCH]) + 0.5f);
    d.sub = wave_name(wave_index(a->patch));
    char title[40]; title_of(a, title, sizeof title); d.title = title;
    if (a->card >= 0) { d.idx = a->card + 1; d.total = APP_NCARDS; }
    else { d.idx = scene_demon(a) + 1; d.total = 30; }
    art_display(s, 158, TOP_Y + 2, &d);
    if (!a->lite) { vfd_mask(s, 7, TOP_Y + 1, 134, 134); vfd_mask(s, 156, TOP_Y + 1, 237, 134); }
}

static void annun(Surf *s, int i, const char *t, int lit, uint16_t col) {
    R r = { 276 + i * 24, 3, 22, 16 };
    rrect(s, r, lit ? mulc(col, 52) : RGB(11, 4, 4)); rframe(s, r, lit ? col : K_GRID);
    textc(s, r.x + 11, r.y + 5, 1, lit ? K_WHITE : mulc(col, 46), t, 20);
}

static void draw_header(Ui *u, App *a, Surf *s) {
    char b[48], t[16];
    annun(s, 0, "PL", a->running && !a->mute, K_GREEN);
    annun(s, 1, "RC", a->rec.fp != NULL, K_RED);
    annun(s, 2, "PA", !a->running, K_AMBER);
    annun(s, 3, "MU", a->mute, K_RED);
    annun(s, 4, "BU", a->burst, K_AMBER);
    if (a->rec.error) textfit(s, 8, 5, 2, K_RED, "REC ERROR", 260);
    else if (a->rec.fp) { mmss(t, sizeof t, app_rec_seconds(a)); snprintf(b, sizeof b, "REC %s", t); textfit(s, 8, 5, 2, K_RED, b, 260); }
    else if (a->player.fp) { mmss(t, sizeof t, play_seconds(&a->player)); snprintf(b, sizeof b, "PLAY %s", t); textfit(s, 8, 5, 2, K_WHITE, b, 260); }
    else textfit(s, 8, 5, 2, a->running ? K_WHITE : K_GREY, a->running ? "PLAYING" : "STOPPED", 260);
    fillrect(s, 0, 22, s->w, 1, K_GRID);
    static const char *const nm[PG_COUNT] = { "HSH", "CDX-H", "WAV", "SET" };
    for (int i = 0; i < PG_COUNT; i++) {
        R r = r_tab(i); int on = i == u->page;
        rrect(s, r, on ? K_WHITE : K_PANEL);
        if (!on) rframe(s, r, K_GRID); else fillrect(s, r.x + 2, r.y + r.h - 4, r.w - 4, 3, K_GREEN);
        textbox(s, r, 2, on ? K_BG : K_GREY, nm[i]);
    }
}

static void draw_transport(Ui *u, App *a, Surf *s) {
    R r = r_run(u), rc = r_rec(u);
    fillrect(s, 0, u->h - 70, s->w, 1, K_GRID);
    rrect(s, r, a->running ? K_GREEN : K_PANEL2); rframe(s, r, a->running ? K_WHITE : K_GREEN);
    int cx = r.x + 62, cy = r.y + r.h / 2;
    if (a->running) fillrect(s, cx - 11, cy - 11, 22, 22, K_WHITE);
    else tri(s, cx, cy, 14, 1, K_WHITE);
    textfit(s, r.x + 98, cy - 10, 3, K_WHITE, a->running ? "STOP" : "START", 150);
    int on = a->rec.fp != NULL;
    rrect(s, rc, on ? K_RED : K_PANEL2); rframe(s, rc, K_RED);
    if (on) fillrect(s, rc.x + 18, cy - 9, 18, 18, K_WHITE); else disc(s, rc.x + 27, cy, 10, K_RED);
    textfit(s, rc.x + 48, cy - 7, 2, K_WHITE, "REC", 64);
}

static void slider(Surf *s, R row, const char *label, float v, const char *val) {
    int cy = row.y + row.h / 2;
    textfit(s, row.x + 4, cy - 7, 2, K_GREY, label, SL_X - row.x - 10);
    fillrect(s, SL_X, cy - 4, SL_W, 8, K_DOT);
    fillrect(s, SL_X, cy - 4, (int)(v * SL_W), 8, K_GREEN);
    int hx = SL_X + (int)(v * SL_W);
    rrect(s, (R){ hx - 4, cy - 14, 9, 28 }, K_WHITE);
    textr(s, 396, cy - 7, 2, K_WHITE, val, 52);
}

static void page_play(Ui *u, App *a, Surf *s) {
    char b[48], t[24];
    draw_scope(u, a, s);
    /* 4 cartoes de parametros + VU, como no 3DS */
    int ids[4] = { a->xid, a->yid, P_FB, P_VOL };
    static const int alt[4] = { P_DRIVE, P_FB, P_FOLD, P_NAMT };
    for (int k = 0; k < 4; k++) if (ids[2] == a->xid || ids[2] == a->yid) ids[2] = alt[k];
    static const uint16_t cc[4] = { RGB(255,48,48), RGB(244,238,236), RGB(255,110,96), RGB(255,176,170) };
    for (int i = 0; i < 4; i++) {
        param_text(a->patch, ids[i], t, sizeof t);
        card_box(s, (R){ 6 + i * 98, 206, 94, 40 }, param_name(ids[i]), t, a->patch[ids[i]], cc[i]);
    }
    vumeter(s, 8, 251, 48, 8, 6, 8, a->running ? u->level : 0.0f);

    int scene = a->preset < 0 ? ART_BLANK : preset_sound(a->preset);
    uint8_t rgb[3]; art_accent(scene, rgb); uint16_t ac = rgb3(rgb);
    R pv = r_prev(), nx = r_next(), pn = r_pname();
    rrect(s, pv, K_PANEL2); rframe(s, pv, K_GRID); tri(s, pv.x + pv.w / 2, pv.y + pv.h / 2, 11, -1, K_WHITE);
    rrect(s, nx, K_PANEL2); rframe(s, nx, K_GRID); tri(s, nx.x + nx.w / 2, nx.y + nx.h / 2, 11, 1, K_WHITE);
    rrect(s, pn, K_PANEL); rframe(s, pn, ac);
    char title[40]; title_of(a, title, sizeof title);
    snprintf(b, sizeof b, "%s%s", title, a->modified ? "*" : "");
    textbox(s, pn, 2, K_WHITE, b);

    /* pad XY */
    R pad = r_pad(u);
    rrect(s, pad, K_PANEL); rframe(s, pad, u->pad_on ? ac : K_GRID);
    for (int i = 1; i < 4; i++) {
        fillrect(s, pad.x + pad.w * i / 4, pad.y + 2, 1, pad.h - 4, K_DOT);
        fillrect(s, pad.x + 2, pad.y + pad.h * i / 4, pad.w - 4, 1, K_DOT);
    }
    float fx = u->pad_on ? u->pad_sx : a->patch[a->xid], fy = u->pad_on ? u->pad_sy : a->patch[a->yid];
    int cx = pad.x + 1 + (int)(fx * (float)(pad.w - 3)), cy = pad.y + 1 + (int)((1.0f - fy) * (float)(pad.h - 3));
    fillrect(s, cx, pad.y + 2, 1, pad.h - 4, mulc(ac, 110)); fillrect(s, pad.x + 2, cy, pad.w - 4, 1, mulc(ac, 110));
    disc(s, cx, cy, 14, mulc(ac, 90)); disc(s, cx, cy, 9, u->pad_on ? K_WHITE : ac);
    if (!a->lite) vfd_mask(s, pad.x + 1, pad.y + 1, pad.w - 2, pad.h - 2);
    snprintf(b, sizeof b, "Y: %s", param_name(a->yid)); textfit(s, pad.x + 7, pad.y + 7, 1, K_GREY, b, 140);
    snprintf(b, sizeof b, "X: %s", param_name(a->xid)); textc(s, pad.x + pad.w / 2, pad.y + pad.h - 13, 1, K_GREY, b, 200);

    static const char *const an[3] = { "MUTATE", "SUMMON", "EDIT >" };
    for (int i = 0; i < 3; i++) {
        R r = r_act(u, i); rrect(s, r, K_PANEL2); rframe(s, r, i == 1 ? K_RED : K_GRID);
        textbox(s, r, 2, i == 1 ? K_RED : K_WHITE, an[i]);
    }
    /* BURST e MUTE (eram X e Y) */
    for (int k = 0; k < 2; k++) {
        R r = k ? r_mute(u) : r_burst(u); int on = k ? a->mute : a->burst;
        rrect(s, r, on ? (k ? K_WHITE : K_GREEN) : K_PANEL2); rframe(s, r, k ? K_WHITE : K_RED);
        textc(s, r.x + r.w / 2, r.y + 30, 3, on ? (k ? K_BG : K_WHITE) : K_WHITE, k ? "MUTE" : "BURST", r.w - 6);
        textc(s, r.x + r.w / 2, r.y + 68, 1, on ? (k ? K_BG : K_WHITE) : K_GREY, a->latch ? "TAP" : "HOLD", r.w - 6);
    }
    /* STICK (era o Circle Pad): X = bend, Y = drive */
    R st = r_stick(u); int scx = st.x + st.w / 2, scy = st.y + st.h / 2;
    int sm = a->stickmode;
    disc(s, scx, scy, 47, sm ? K_GRID : K_PANEL2); disc(s, scx, scy, 45, K_PANEL);
    fillrect(s, scx - 45, scy, 91, 1, K_DOT); fillrect(s, scx, scy - 45, 1, 91, K_DOT);
    if (sm) disc(s, scx + (int)(a->bend * 30.0f), scy - (int)(a->xdrive * 30.0f), 14, (a->bend != 0.0f || a->xdrive != 0.0f) ? K_WHITE : K_GREEN);
    textc(s, scx, st.y + 8, 1, K_GREY, sm == 0 ? "STICK OFF" : (sm == 2 ? "TILT" : "BEND/DRIVE"), 90);

    snprintf(b, sizeof b, "%d%%", (int)(a->patch[P_VOL] * 100.0f + 0.5f));
    slider(s, r_vol(u), "VOLUME", a->patch[P_VOL], b);
    snprintf(b, sizeof b, "%d%%", (int)(a->gain * 200.0f + 0.5f));
    slider(s, r_gain(u), "GAIN", a->gain, b);
    fillrect(s, SL_X + SL_W / 2, r_gain(u).y + 2, 1, 6, K_WHITE);                 /* marca do 100% */
}

static void page_edit(Ui *u, App *a, Surf *s) {
    static const uint16_t mcol[N_MODULES] = { RGB(255,48,48), RGB(244,238,236), RGB(255,110,96), RGB(255,176,170), RGB(244,238,236) };
    draw_scope(u, a, s);
    for (int i = 0; i < N_MODULES; i++) {
        R r = r_mtile(i); int on = i == u->module;
        rrect(s, r, on ? mcol[i] : K_PANEL); if (!on) rframe(s, r, K_GRID);
        textbox(s, r, 1, on ? K_BG : mcol[i], modules[i].name);
    }
    R bk = r_mtile(N_MODULES); rrect(s, bk, K_PANEL2); rframe(s, bk, K_WHITE); textbox(s, bk, 1, K_WHITE, "< PAD");
    textfit(s, 8, 250, 1, K_GREY, modules[u->module].desc, 384);
    uint16_t mc = mcol[u->module];
    const Module *m = &modules[u->module];
    for (int i = 0; i < m->count; i++) {
        R row = r_erow(u, i); int id = m->first + i, n = param_discrete(id);
        char val[24]; param_text(a->patch, id, val, sizeof val);
        rrect(s, row, K_PANEL);
        textfit(s, row.x + 8, row.y + 5, 2, K_GREY, param_name(id), 240);
        textr(s, row.x + row.w - 8, row.y + 5, 2, K_WHITE, val, 130);
        R c = c_ctl(row); int cy = c.y + c.h / 2;
        if (n == 0) {
            float v = a->patch[id];
            fillrect(s, ES_X, cy - 3, ES_W, 6, K_DOT); fillrect(s, ES_X, cy - 3, (int)(v * ES_W), 6, mc);
            int hx = ES_X + (int)(v * ES_W); if (hx < ES_X + 4) hx = ES_X + 4; if (hx > ES_X + ES_W - 4) hx = ES_X + ES_W - 4;
            rrect(s, (R){ hx - 4, c.y, 9, c.h }, K_WHITE);
        } else if (n <= 4) {
            int cur = (int)(a->patch[id] * (float)n); if (cur >= n) cur = n - 1;
            for (int k = 0; k < n; k++) {
                float tv[P_COUNT]; memcpy(tv, a->patch, sizeof tv); tv[id] = ((float)k + 0.5f) / (float)n;
                char op[24]; param_text(tv, id, op, sizeof op);
                R p = c_pill(row, n, k); rrect(s, p, k == cur ? mc : K_PANEL2); rframe(s, p, k == cur ? mc : K_GRID);
                textbox(s, p, 1, k == cur ? K_BG : K_GREY, op);
            }
        } else {
            for (int d = -1; d <= 1; d += 2) {
                R p = c_step(row, d); rrect(s, p, K_PANEL2); rframe(s, p, K_GRID); tri(s, p.x + p.w / 2, p.y + p.h / 2, 8, d, mc);
            }
            textc(s, row.x + row.w / 2, cy - 7, 2, K_WHITE, val, 200);
        }
    }
}

static void page_cards(Ui *u, App *a, Surf *s) {
    for (int i = 0; i < APP_NCARDS; i++) {
        R r = r_card(u, i); int on = i == a->card, d = app_card_demon(i);
        rrect(s, r, on ? mulc(K_RED, 70) : K_PANEL); rframe(s, r, on ? K_WHITE : K_GRID);
        int art_h = r.h - 18;
        g_ls = s; g_lt = a->lite ? 2 : 3;
        goetia_draw(&goetia_registry[d], r.x + r.w / 2, r.y + 2 + art_h / 2, 18, ls_line, NULL, on ? K_WHITE : K_LIME, K_RED);
        if (!a->lite) vfd_mask(s, r.x + 1, r.y + 1, r.w - 2, art_h);
        char nm[16]; snprintf(nm, sizeof nm, "%.10s", goetia_registry[d].name);
        char *hy = strchr(nm, '-'); if (hy) *hy = 0;
        textc(s, r.x + r.w / 2, r.y + r.h - 13, 1, on ? K_WHITE : K_GREY, nm, r.w - 2);
    }
}

static void page_wav(Ui *u, App *a, Surf *s) {
    char b[48];
    R L = r_flist(u);
    if (!a->nfiles) textfit(s, 8, L.y + 20, 1, K_GREY, "NO RECORDINGS YET. TAP REC, THEN START.", 380);
    for (int k = 0; k < a->nfiles; k++) {
        int y = L.y + k * FROW_H - u->scroll;
        if (y + FROW_H <= L.y || y >= L.y + L.h) continue;
        R r = { 4, y, 386, FROW_H - 3 }; int sel = k == a->fsel, pl = a->player.fp && !strcmp(a->play_name, a->files[k].name);
        rrect(s, r, sel ? K_GREEN : K_PANEL);
        if (pl) {
            float len = play_length(&a->player), f = len > 0 ? play_seconds(&a->player) / len : 0; if (f > 1) f = 1;
            fillrect(s, r.x + 1, r.y + r.h - 4, (int)(f * (float)(r.w - 2)), 3, K_WHITE);
            tri(s, r.x + 10, r.y + 17, 6, 1, sel ? K_BG : K_RED);
        }
        textfit(s, r.x + (pl ? 22 : 8), r.y + 11, 2, sel ? K_BG : K_WHITE, a->files[k].name, 286);
        mmss(b, sizeof b, pl ? play_seconds(&a->player) : a->files[k].secs);
        textr(s, r.x + r.w - 8, r.y + 11, 2, sel ? K_BG : K_GREY, b, 70);
    }
    /* cobre o que passou da lista (linhas cortadas pela rolagem) e redesenha o titulo */
    fillrect(s, 0, TAB_Y + TAB_H + 1, s->w, L.y - (TAB_Y + TAB_H + 1), K_BG);
    snprintf(b, sizeof b, "RECORDINGS: %d", a->nfiles);
    textfit(s, 8, TOP_Y + 4, 2, K_GREEN, b, 380);
    fillrect(s, 0, L.y + L.h, s->w, FROW_H, K_BG);
    if (max_scroll(u, a) > 0) {
        int th = L.h * L.h / (a->nfiles * FROW_H); if (th < 16) th = 16;
        fillrect(s, 394, L.y, 3, L.h, K_DOT); fillrect(s, 394, L.y + (L.h - th) * u->scroll / max_scroll(u, a), 3, th, K_GREEN);
    }
    int has = a->nfiles > 0, playing = has && a->player.fp && !strcmp(a->play_name, a->files[a->fsel].name);
    const char *bt[4] = { playing ? "STOP" : "PLAY", "RENAME", u->del_arm ? "SURE?" : "DELETE", "SHARE" };
    for (int i = 0; i < 4; i++) {
        R r = r_fbtn(u, i); int hot = (i == 0 && playing) || (i == 2 && u->del_arm);
        rrect(s, r, hot ? (i ? K_RED : K_WHITE) : K_PANEL2); rframe(s, r, i == 2 ? K_RED : K_GRID);
        textbox(s, r, i == 0 || i == 3 ? 2 : 1, hot ? K_BG : (has ? (i == 2 ? K_RED : K_WHITE) : K_GRID), bt[i]);
    }
    snprintf(b, sizeof b, "%d%%", (int)(a->wavvol * 125.0f + 0.5f));
    slider(s, r_wavvol(u), "LEVEL", a->wavvol, b);
}

static void page_set(Ui *u, App *a, Surf *s) {
    for (int i = 0; i < SET_N; i++) {
        R row = r_srow(u, i); int cy = row.y + row.h / 2;
        rrect(s, row, K_PANEL);
        textfit(s, row.x + 6, cy - (strlen(set_nm[i]) > 9 ? 3 : 7), strlen(set_nm[i]) > 9 ? 1 : 2, K_GREY, set_nm[i], 108);
        if (set_n[i] == 0) {
            float v = *set_float(a, i); char val[12];
            if (i == S_CHAR) snprintf(val, sizeof val, "%s", v < 0.34f ? "TAPE" : (v > 0.66f ? "DIGI" : "WORN"));
            else snprintf(val, sizeof val, "%d%%", (int)(v * 100.0f + 0.5f));
            fillrect(s, SS_X, cy - 3, SS_W, 6, K_DOT); fillrect(s, SS_X, cy - 3, (int)(v * SS_W), 6, K_GREEN);
            rrect(s, (R){ SS_X + (int)(v * SS_W) - 4, cy - 13, 9, 26 }, K_WHITE);
            textr(s, 392, cy - 7, 2, K_WHITE, val, 52);
        } else {
            int cur = *set_int(a, i);
            for (int k = 0; k < set_n[i]; k++) {
                R p = s_pill(row, set_n[i], k); rrect(s, p, k == cur ? K_GREEN : K_PANEL2); rframe(s, p, k == cur ? K_GREEN : K_GRID);
                textbox(s, p, set_n[i] == 2 ? 2 : 1, k == cur ? K_BG : K_GREY, set_op[i][k]);
            }
        }
    }
    textfit(s, 8, B(u) - 18, 1, K_WHITE, APP_VERSION, 200);
    textr(s, 392, B(u) - 18, 1, K_GREY, "SHARE: MUSIC/INTONARUMORI", 190);
}

/* abertura: o mesmo painel do 3DS (tela de cima 400x240 + de baixo 320x240) centrado na tela vertical */
static int draw_intro(Ui *u, Surf *s, long long now) {
    static uint16_t tp[400 * 240], bp[320 * 240];
    Surf top = { tp, 400, 240 }, bot = { bp, 320, 240 };
    if (u->intro_t0 < 0) u->intro_t0 = now;
    int ft = (int)((now - u->intro_t0) * 30 / 1000);
    if (ft >= ART_INTRO_FRAMES) return 0;
    art_intro(&top, &bot, ft);
    int y0 = u->h / 2 - 240;
    for (int x = 0; x < 400; x++) memcpy(s->px + x * s->h + (s->h - 240 - y0), tp + x * 240, 240 * 2);
    for (int x = 0; x < 320; x++) memcpy(s->px + (x + 40) * s->h + (s->h - 480 - y0), bp + x * 240, 240 * 2);
    return 1;
}

void ui_draw(Ui *u, App *a, Surf *s, long long now) {
    fillrect(s, 0, 0, s->w, s->h, K_BG);
    if (u->intro) { if (draw_intro(u, s, now)) return; u->intro = 0; }

    /* o que o main.c do 3DS fazia a cada quadro */
    if (u->pad_on) {                                    /* SMOOTH: o pad persegue o dedo (30 quadros/s) */
        float al = 1.0f - 0.85f * a->smooth, al2 = 1.0f - (1.0f - al) * (1.0f - al);
        u->pad_sx += (u->pad_tx - u->pad_sx) * al2; u->pad_sy += (u->pad_ty - u->pad_sy) * al2;
        pad_apply(u, a);
    }
    app_analog(a);
    app_tick(a, now);
    if (u->del_arm && now - u->del_t > 2500) u->del_arm = 0;
    float pk = a->running ? a->synth.peak : 0.0f;
    u->level = pk > u->level ? pk : u->level * 0.72f;
    if (u->level > 1.0f) u->level = 1.0f;
    u->frame++; if (u->demon_t > 0) u->demon_t--;

    draw_header(u, a, s);
    switch (u->page) {
    case PG_HSH:  if (u->sub) page_edit(u, a, s); else page_play(u, a, s); break;
    case PG_CDXH: page_cards(u, a, s); break;
    case PG_WAV:  page_wav(u, a, s); break;
    case PG_SET:  page_set(u, a, s); break;
    }
    draw_transport(u, a, s);
}

void ui_blit(const Surf *s, uint16_t *dst, int stride) {
    for (int y = 0; y < s->h; y++) {
        uint16_t *d = dst + (size_t)y * (size_t)stride;
        const uint16_t *src = s->px + (s->h - 1 - y);
        for (int x = 0; x < s->w; x++) d[x] = src[(size_t)x * (size_t)s->h];
    }
}
