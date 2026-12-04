/* Passo 1: motor de noise + DAMAGE + gravador, no PC. */
#include "synth.h"
#include "damage.h"
#include "rec.h"
#include "goetia.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FALHOU: " __VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    static Synth S; static int16_t buf[512 * 2];
    for (int p = 0; p < N_PRESETS; p++) {
        float v[P_COUNT]; patch_default(v); patch_preset(v, p); v[P_VOL] = 0.6f;
        synth_init(&S, 0xABCD1234u + p);
        double sq = 0; int n = 0;
        for (int b = 0; b < 190; b++) {
            synth_render(&S, v, 0, 0, 0, 0, buf, 512);
            if (b > 8) for (int i = 0; i < 512; i++) { sq += (double)buf[i * 2] * buf[i * 2]; n++; }
        }
        CHECK(sqrt(sq / n) / 32768.0 > 0.01, "preset %d mudo", p);
    }
    patch_seed(99);
    for (int t = 0; t < 2000; t++) {
        float v[P_COUNT]; patch_default(v); patch_randomize(v); v[P_VOL] = 1.0f;
        synth_init(&S, 1000 + t);
        for (int b = 0; b < 6; b++) synth_render(&S, v, (b - 3) * 0.4f, (b % 2) ? 1.f : -1.f, b == 2, b == 4, buf, 512);
    }
    CHECK(goetia_count >= 30, "menos de 30 demonios");
    static Damage D; damage_init(&D);
    int16_t a[1024], c[1024];
    for (int i = 0; i < 1024; i++) a[i] = c[i] = (int16_t)(sin(i * 0.05) * 12000);
    damage_process(&D, a, 512, 0.0f, 0.5f);
    CHECK(!memcmp(a, c, sizeof a), "DAMAGE 0%% alterou o audio");

    static Rec r; static int16_t ring[REC_RING_FRAMES * 2];
    CHECK(rec_open(&r, "build", SYN_RATE, ring) == 0, "rec_open");
    for (int i = 0; i < 100; i++) { rec_push(&r, c, 512); rec_pump(&r); }
    char path[96]; snprintf(path, sizeof path, "%s", r.path);
    CHECK(rec_close(&r) == 0, "rec_close");
    uint32_t rate; float secs;
    CHECK(rec_wav_info(path, &rate, &secs) == 0 && rate == SYN_RATE && secs > 1.5f, "wav invalido");
    remove(path);
    printf(bad ? "ENGINE: %d FALHAS\n" : "ENGINE: TUDO OK\n", bad);
    return bad != 0;
}
