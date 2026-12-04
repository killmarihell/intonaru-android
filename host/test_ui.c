/* Passos 3 e 4: telas e toque no PC. Gera imagens .ppm em build/ para olhar. */
#include "ui.h"
#include "art.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FALHOU: " __VA_ARGS__); printf("\n"); } } while (0)

static App a; static Ui u;
static uint16_t *fb, *out; static Surf s; static long long now = 1000;
static const char *outdir;

static void frame(void) {
    static int16_t buf[APP_BLOCK * 2];
    app_audio(&a, buf, APP_BLOCK); app_audio(&a, buf, APP_BLOCK); app_pump(&a);
    now += 33; ui_draw(&u, &a, &s, now);
}
static void shot(const char *name) {
    frame(); ui_blit(&s, out, s.w);
    char p[300]; snprintf(p, sizeof p, "%s/%s_%d.ppm", outdir, name, u.h);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s.w, s.h);
    for (int i = 0; i < s.w * s.h; i++) {
        uint16_t c = out[i]; unsigned char rgb[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}
/* acha o centro da area que responde (kind,arg,arg2) varrendo todos os pixels: prova que desenho/toque existem */
static int find(int kind, int arg, int arg2, int *cx, int *cy) {
    long sx = 0, sy = 0, n = 0;
    for (int y = 0; y < u.h; y++) for (int x = 0; x < UI_W; x++) {
        UiHit h = ui_hit(&u, &a, x, y);
        if (h.kind == kind && (arg < 0 || h.arg == arg) && (arg2 == -99 || h.arg2 == arg2)) { sx += x; sy += y; n++; }
    }
    if (!n) return 0;
    *cx = (int)(sx / n); *cy = (int)(sy / n); return (int)n;
}
static void tap3(int kind, int arg, int arg2) {
    int x, y; if (!find(kind, arg, arg2, &x, &y)) { CHECK(0, "sem area para hit %d/%d/%d (pagina %d)", kind, arg, arg2, u.page); return; }
    ui_touch(&u, &a, 0, UI_DOWN, x, y, now); frame(); ui_touch(&u, &a, 0, UI_UP, x, y, now);
}
static void tap(int kind, int arg) { tap3(kind, arg, -99); }
static void minsize(int kind, int arg, const char *what) {
    int x, y, n = find(kind, arg, -99, &x, &y);
    CHECK(n >= 1500, "alvo pequeno demais: %s (%d px logicos)", what, n);
}

static void all(int h) {
    ui_init(&u); ui_set_height(&u, h); s.w = UI_W; s.h = u.h; u.intro = 0;
    char dir[300]; snprintf(dir, sizeof dir, "%s/uidata", outdir);
    char cmd[320]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir); if (system(cmd)) exit(1);
    app_init(&a, dir, 42);

    shot("1_stopped");
    CHECK(!a.running, "abre parado");
    tap(H_RUN, -1); CHECK(a.running, "START");
    for (int i = 0; i < 20; i++) frame();
    shot("2_playing");
    static const int play_hits[] = { H_RUN, H_REC, H_PREV, H_NEXT, H_PAD, H_MUTATE, H_SUMMON, H_EDIT, H_BURST, H_MUTE, H_STICK, H_VOL, H_GAIN };
    for (unsigned i = 0; i < sizeof play_hits / sizeof *play_hits; i++) minsize(play_hits[i], -1, "tela HSH");

    int c0 = a.card; tap(H_NEXT, -1); CHECK(a.card == (c0 + 1) % APP_NCARDS, "proximo");
    tap(H_PREV, -1); CHECK(a.card == c0, "anterior");

    /* multitoque: BURST segurado + pad + stick ao mesmo tempo */
    int bx, by, px, py, sx, sy; find(H_BURST, -1, -99, &bx, &by); find(H_PAD, -1, -99, &px, &py); find(H_STICK, -1, -99, &sx, &sy);
    float ox = a.patch[a.xid], oy = a.patch[a.yid];
    a.spring = 1;
    ui_touch(&u, &a, 0, UI_DOWN, bx, by, now);
    ui_touch(&u, &a, 1, UI_DOWN, px + 100, py, now);
    ui_touch(&u, &a, 2, UI_DOWN, sx + 44, sy, now);
    for (int i = 0; i < 10; i++) frame();
    CHECK(a.burst && a.patch[a.xid] > 0.6f && a.bend > 0.9f, "multitoque burst=%d x=%.2f bend=%.2f", a.burst, a.patch[a.xid], a.bend);
    shot("3_multitouch");
    ui_touch(&u, &a, 1, UI_UP, px, py, now); ui_touch(&u, &a, 2, UI_UP, sx, sy, now); ui_touch(&u, &a, 0, UI_UP, bx, by, now);
    CHECK(!a.burst && a.bend == 0 && a.patch[a.xid] == ox && a.patch[a.yid] == oy, "soltar / SPRING");
    a.spring = 0;
    a.latch = 1; tap(H_MUTE, -1); CHECK(a.mute, "LATCH liga"); tap(H_MUTE, -1); CHECK(!a.mute, "LATCH desliga"); a.latch = 0;

    /* editor: todos os parametros alcancaveis */
    tap(H_EDIT, -1); CHECK(u.sub == 1, "EDIT");
    for (int m = 0; m < N_MODULES; m++) {
        tap(H_MODTILE, m);
        char n[32]; snprintf(n, sizeof n, "4_edit%d", m); shot(n);
        for (int i = 0; i < modules[m].count; i++) {
            int id = modules[m].first + i, nopt = param_discrete(id), x, y;
            if (nopt == 0) CHECK(find(H_PSLIDER, id, -99, &x, &y) > 0, "slider %s", param_name(id));
            else if (nopt <= 4) { for (int k = 0; k < nopt; k++) CHECK(find(H_PPILL, id, k, &x, &y) > 0, "pill %s %d", param_name(id), k); }
            else CHECK(find(H_PSTEP, id, 1, &x, &y) > 0 && find(H_PSTEP, id, -1, &x, &y) > 0, "stepper %s", param_name(id));
        }
    }
    CHECK(ui_back(&u, &a) && u.sub == 0, "voltar sai do editor");
    CHECK(!ui_back(&u, &a), "voltar na tela principal sai do app");

    /* 30 cards */
    a.running = 0;
    tap(H_TAB, PG_CDXH);
    for (int i = 0; i < APP_NCARDS; i++) minsize(H_CARD, i, "card");
    tap(H_CARD, 23); CHECK(a.card == 23 && a.running, "card carrega e toca");
    for (int i = 0; i < 50; i++) frame();
    shot("5_cards");

    /* gravar e a aba WAV */
    for (int n = 0; n < 20; n++) { tap(H_REC, -1); for (int i = 0; i < 6; i++) frame(); tap(H_REC, -1); }
    CHECK(a.nfiles == 20, "20 gravacoes (%d)", a.nfiles);
    tap(H_TAB, PG_WAV); shot("6_wav");
    int lx, ly; find(H_FLIST, -1, -99, &lx, &ly);
    ui_touch(&u, &a, 0, UI_DOWN, lx, ly + 150, now); ui_touch(&u, &a, 0, UI_MOVE, lx, ly - 150, now); ui_touch(&u, &a, 0, UI_UP, lx, ly - 150, now);
    CHECK(u.scroll > 0 && a.fsel == 0, "arrastar rola sem selecionar (%d)", u.scroll);
    shot("6_wav_scrolled");
    tap(H_FREN, -1); CHECK(u.request == REQ_RENAME, "pedido de renomear"); u.request = 0;
    tap(H_FSHARE, -1); CHECK(u.request == REQ_SHARE, "pedido de compartilhar"); u.request = 0;
    tap(H_FPLAY, -1); CHECK(a.player.fp != NULL, "play");
    tap(H_FDEL, -1); CHECK(u.del_arm && a.nfiles == 20, "1o toque arma");
    shot("6_wav_armed");
    tap(H_FDEL, -1); CHECK(a.nfiles == 19 && !a.player.fp, "2o toque apaga");

    tap(H_TAB, PG_SET); shot("7_set");
    for (int i = 0; i < 10; i++) { int x, y; CHECK(find(H_SSLIDER, i, -99, &x, &y) || find(H_SPILL, i, -99, &x, &y), "linha SET %d", i); }
    tap3(H_SPILL, 3, 2); CHECK(a.stickmode == 2, "STICK = TILT");
    a.tilt_x = 0.8f; frame(); CHECK(a.bend > 0.7f, "inclinacao");
    tap3(H_SPILL, 3, 0); a.tilt_x = 0.8f; frame(); CHECK(a.bend == 0, "STICK OFF");
    tap(H_TAB, PG_HSH); CHECK(u.page == PG_HSH, "volta");

    /* toques aleatorios multiplos: nada pode quebrar (ASAN) */
    srand(5);
    for (int i = 0; i < 6000; i++) {
        int id = rand() % 3, ph = rand() % 4, x = rand() % UI_W, y = rand() % u.h;
        ui_touch(&u, &a, id, ph, x, y, now);
        if (!(i % 7)) frame();
        u.request = 0;
    }
    ui_release_all(&u, &a); app_background(&a);
}

int main(int argc, char **argv) {
    outdir = argc > 1 ? argv[1] : "build";
    fb = malloc(UI_W * UI_HMAX * 2); out = malloc(UI_W * UI_HMAX * 2); s.px = fb;
    all(UI_HMIN); all(860); all(UI_HMAX);
    /* abertura */
    ui_init(&u); ui_set_height(&u, 860); s.h = u.h; u.intro = 1;
    char dir[300]; snprintf(dir, sizeof dir, "%s/uidata", outdir); app_init(&a, dir, 1);
    now = 5000; ui_draw(&u, &a, &s, now);
    now += 3000; ui_draw(&u, &a, &s, now); ui_blit(&s, out, s.w);
    { char p[300]; snprintf(p, sizeof p, "%s/0_intro_860.ppm", outdir); FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s.w, s.h);
      for (int i = 0; i < s.w * s.h; i++) { uint16_t c = out[i]; unsigned char rgb[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) }; fwrite(rgb, 1, 3, f); } fclose(f); }
    for (int i = 0; i < 200; i++) { now += 33; ui_draw(&u, &a, &s, now); }
    CHECK(!u.intro, "abertura termina sozinha");
    free(fb); free(out);
    printf(bad ? "UI: %d FALHAS\n" : "UI: TUDO OK\n", bad);
    return bad != 0;
}
