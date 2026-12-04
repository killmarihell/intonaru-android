/* Passo 2: nucleo do app no PC. */
#include "app.h"
#include "goetia.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FALHOU: " __VA_ARGS__); printf("\n"); } } while (0)

static double run_rms(App *a, int blocks, int *peak) {
    static int16_t buf[APP_BLOCK * 2];
    double sq = 0; int n = 0, pk = 0;
    for (int b = 0; b < blocks; b++) {
        app_audio(a, buf, APP_BLOCK);
        app_pump(a);
        for (int i = 0; i < APP_BLOCK * 2; i++) { sq += (double)buf[i] * buf[i]; n++; if (abs(buf[i]) > pk) pk = abs(buf[i]); }
    }
    if (peak) *peak = pk;
    return sqrt(sq / n) / 32768.0;
}

int main(int argc, char **argv) {
    char dir[256]; snprintf(dir, sizeof dir, "%s/appdata", argc > 1 ? argv[1] : "build");
    char cmd[300]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir); if (system(cmd)) return 1;
    static App a;
    app_init(&a, dir, 1234);
    CHECK(!a.running, "deveria abrir parado");
    CHECK(a.preset == 15 && a.card == 29, "preset inicial");
    CHECK(run_rms(&a, 20, NULL) == 0.0, "parado nao pode soar");
    app_toggle_run(&a);
    CHECK(run_rms(&a, 40, NULL) > 0.01, "start sem som");
    app_toggle_run(&a);
    run_rms(&a, 2, NULL);
    CHECK(run_rms(&a, 10, NULL) == 0.0, "stop nao silenciou");

    /* 30 cards: todos soam, sao estaveis e diferentes entre si */
    static float pv[APP_NCARDS][P_COUNT];
    app_toggle_run(&a);
    double lo = 9, hi = 0; int quiet = 0;
    for (int k = 0; k < APP_NCARDS; k++) {
        app_load_card(&a, k); memcpy(pv[k], a.patch, sizeof pv[k]);
        synth_init(&a.synth, 77);
        run_rms(&a, 10, NULL);
        double r = run_rms(&a, 150, NULL);
        if (r < lo) lo = r;
        if (r > hi) hi = r;
        if (r < 0.03) { char nm[32]; app_card_name(k, nm, sizeof nm); printf("  card baixo: %d %s rms %.4f\n", k, nm, r); quiet++; }
    }
    printf("30 cards: rms %.3f .. %.3f\n", lo, hi);
    CHECK(quiet == 0, "%d cards quase mudos", quiet);
    for (int k = 0; k < APP_NCARDS; k++) {
        app_load_card(&a, k);
        CHECK(!memcmp(pv[k], a.patch, sizeof pv[k]), "card %d nao e estavel", k);
        for (int j = 0; j < k; j++) CHECK(memcmp(pv[k], pv[j], sizeof pv[k]), "cards %d e %d iguais", j, k);
    }
    app_load_card(&a, 29); app_step_card(&a, 1); CHECK(a.card == 0, "volta do ultimo ao primeiro");

    /* GAIN: 0 = mudo; 200% sobe sem estourar */
    app_load_card(&a, 29); a.patch[P_VOL] = 0.5f;
    int pk;
    synth_init(&a.synth, 5); a.gain = 0.5f; run_rms(&a, 10, NULL); double r1 = run_rms(&a, 60, NULL);
    synth_init(&a.synth, 5); a.gain = 1.0f; run_rms(&a, 10, NULL); double r2 = run_rms(&a, 60, &pk);
    a.gain = 0.0f; run_rms(&a, 2, NULL); double r0 = run_rms(&a, 10, NULL);
    a.gain = 0.5f;
    printf("gain 0/100/200%%: %.3f %.3f %.3f (pico %d)\n", r0, r1, r2, pk);
    CHECK(r0 == 0.0 && r2 > r1 * 1.15 && pk <= 32440, "gain");

    /* gravar -> aparece na lista -> renomear -> tocar com o synth parado -> apagar */
    CHECK(app_rec_toggle(&a) == 0, "rec start");
    run_rms(&a, 100, NULL);
    CHECK(app_rec_seconds(&a) > 1.4f, "rec nao conta");
    app_rec_toggle(&a);
    CHECK(a.nfiles == 1 && a.files[0].secs > 1.4f, "lista de arquivos (%d)", a.nfiles);
    CHECK(app_rename(&a, "  meu/ruido. ") == 1 && !strcmp(a.files[0].name, "meu_ruido.wav"), "rename: %s", a.files[0].name);
    app_toggle_run(&a); run_rms(&a, 3, NULL);
    app_play_toggle(&a);
    CHECK(run_rms(&a, 30, NULL) > 0.01, "reproducao muda");
    run_rms(&a, 100, NULL); app_tick(&a, 0);
    CHECK(!a.player.fp, "reproducao nao parou sozinha");
    app_rec_toggle(&a); run_rms(&a, 5, NULL);
    app_background(&a);
    CHECK(!a.rec.fp && !a.running && a.nfiles == 2, "background fecha gravacao (%d)", a.nfiles);
    a.fsel = 0; CHECK(app_delete(&a) && a.nfiles == 1, "apagar");

    /* ajustes sobrevivem a reabrir */
    a.gain = 0.75f; a.lite = 1; a.automut = 2; a.patch[P_VOL] = 0.33f; app_save_settings(&a);
    static App b; app_init(&b, dir, 99);
    CHECK(b.gain == 0.75f && b.lite == 1 && b.automut == 2 && fabsf(b.patch[P_VOL] - 0.33f) < 1e-6f && !b.running, "settings");

    /* AUTO-MUT */
    app_toggle_run(&b); app_tick(&b, 0); app_tick(&b, 25000);
    CHECK(b.modified, "automut");
    printf(bad ? "APP: %d FALHAS\n" : "APP: TUDO OK\n", bad);
    return bad != 0;
}
