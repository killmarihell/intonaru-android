#include "app.h"
#include "goetia.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <dirent.h>
#include <sys/stat.h>

#define SETTINGS_MAGIC 0x32534D49u   /* "IMS2" */

static uint32_t app_rand(App *a) {
    uint32_t x = a->rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return a->rng = x;
}
float app_gain_x(const App *a) { return a->gain * 2.0f; }

/* ---------------- patches / cards ---------------- */
int app_card_demon(int k) { return ((k % 30) + 30) % 30; }

void app_card_name(int k, char *out, size_t n) {
    snprintf(out, n, "%s", goetia_registry[app_card_demon(k)].name);
}

static void xy_for(App *a, int slot) { patch_xy(slot, &a->xid, &a->yid); }

/* IGUAL ao demon_load do 3DS */
static void load_card_locked(App *a, int k) {
    int d = app_card_demon(k), p = demon_preset(d);
    if (p >= 0) { patch_preset(a->patch, p); xy_for(a, p); }
    else {
        patch_seed((uint32_t)d * 7919u + 13u);
        patch_preset(a->patch, d / 2);
        patch_summon(a->patch, goetia_demon_depth(&goetia_registry[d]));
        patch_seed(app_rand(a) | 1u);                        /* devolve o RNG ao acaso */
        xy_for(a, d / 2);
    }
    a->preset = p; a->card = k; a->demon = d; a->modified = 0;
}

void app_load_card(App *a, int k) {
    if (k < 0 || k >= APP_NCARDS) return;
    pthread_mutex_lock(&a->alock);
    load_card_locked(a, k);
    pthread_mutex_unlock(&a->alock);
}

void app_step_card(App *a, int dir) {
    int k = a->card >= 0 ? a->card : (a->demon >= 0 ? a->demon : 0);
    app_load_card(a, (k + APP_NCARDS + (dir > 0 ? 1 : -1)) % APP_NCARDS);
}

void app_mutate(App *a) {
    pthread_mutex_lock(&a->alock);
    patch_mutate(a->patch); a->modified = 1;
    pthread_mutex_unlock(&a->alock);
}

void app_summon(App *a) {
    pthread_mutex_lock(&a->alock);
    a->demon = (int)(app_rand(a) % goetia_count);
    patch_summon(a->patch, goetia_demon_depth(&goetia_registry[a->demon]));
    a->preset = -1; a->card = -1; a->modified = 0;
    pthread_mutex_unlock(&a->alock);
}

void app_toggle_run(App *a) {
    pthread_mutex_lock(&a->alock);
    a->running ^= 1;
    pthread_mutex_unlock(&a->alock);
}

/* ---------------- ajustes ---------------- */
typedef struct { uint32_t magic; float smooth, damage, dmgchar, gain, wavvol, vol, mut; int32_t spring, lite, automut, stickmode, latch, screen_on, vibrate; } Saved;

void app_save_settings(App *a) {
    Saved s = { SETTINGS_MAGIC, a->smooth, a->damage, a->dmgchar, a->gain, a->wavvol, a->patch[P_VOL], a->patch[P_MUT],
                a->spring, a->lite, a->automut, a->stickmode, a->latch, a->screen_on, a->vibrate };
    char p[320]; snprintf(p, sizeof p, "%s/settings.dat", a->dir);
    FILE *f = fopen(p, "wb"); if (!f) return;
    fwrite(&s, sizeof s, 1, f); fclose(f);
}

static float sane(float v, float def) { return (v >= 0.0f && v <= 1.0f) ? v : def; }

void app_load_settings(App *a) {
    char p[320]; snprintf(p, sizeof p, "%s/settings.dat", a->dir);
    FILE *f = fopen(p, "rb"); if (!f) return;
    Saved s; int ok = fread(&s, sizeof s, 1, f) == 1 && s.magic == SETTINGS_MAGIC; fclose(f);
    if (!ok) return;
    a->smooth = sane(s.smooth, a->smooth); a->damage = sane(s.damage, 0); a->dmgchar = sane(s.dmgchar, 0);
    a->gain = sane(s.gain, 0.5f); a->wavvol = sane(s.wavvol, 0.8f);
    a->patch[P_VOL] = sane(s.vol, a->patch[P_VOL]); a->patch[P_MUT] = sane(s.mut, a->patch[P_MUT]);
    a->spring = s.spring != 0; a->lite = s.lite != 0; a->automut = (s.automut >= 0 && s.automut <= 3) ? s.automut : 0;
    a->stickmode = s.stickmode & 3; a->latch = s.latch != 0; a->screen_on = s.screen_on != 0; a->vibrate = s.vibrate != 0;
}

/* ---------------- init ---------------- */
void app_init(App *a, const char *data_dir, uint32_t seed) {
    memset(a, 0, sizeof *a);
    pthread_mutex_init(&a->alock, NULL);
    pthread_mutex_init(&a->flock, NULL);
    snprintf(a->dir, sizeof a->dir, "%s", data_dir);
    snprintf(a->recdir, sizeof a->recdir, "%s/rec", a->dir);
    mkdir(a->dir, 0777); mkdir(a->recdir, 0777);
    a->rng = seed ? seed : 1u;
    synth_init(&a->synth, seed ^ 0x9E3779B9u);
    patch_seed(seed | 1u);
    patch_default(a->patch);
    damage_init(&a->dmg);
    a->smooth = 0.35f; a->gain = 0.5f; a->wavvol = 0.8f;
    a->stickmode = 1; a->screen_on = 1;
    patch_preset(a->patch, 15);                       /* igual ao 3DS: abre no slot 15 (ASMODEUS), parado */
    a->preset = 15; a->demon = preset_demon(15); a->card = a->demon;
    patch_xy(15, &a->xid, &a->yid);
    app_load_settings(a);
    app_refresh_files(a);
}

static float dead(float v) {                       /* zona morta e limite, como no 3DS */
    if (fabsf(v) < 0.12f) return 0.0f;
    return v > 1.0f ? 1.0f : (v < -1.0f ? -1.0f : v);
}
void app_analog(App *a) {
    float x = 0, y = 0;
    if (a->stickmode & 1) { x += a->stick_x; y += a->stick_y; }
    if (a->stickmode & 2) { x += a->tilt_x; y += a->tilt_y; }
    a->bend = dead(x); a->xdrive = dead(y);
}

/* ---------------- audio ---------------- */
static void fade(int16_t *d, int frames, float from, float to) {
    for (int i = 0; i < frames; i++) {
        float g = from + (to - from) * ((float)i / (float)frames);
        d[i * 2] = (int16_t)(d[i * 2] * g); d[i * 2 + 1] = (int16_t)(d[i * 2 + 1] * g);
    }
}

/* GAIN do mix final. Ate 100% e multiplicacao pura (100% = bit a bit igual ao 3DS); acima disso um limitador suave. */
static void master_gain(int16_t *d, int frames, float g) {
    if (g > 0.999f && g < 1.001f) return;
    for (int i = 0; i < frames * 2; i++) {
        float o = (float)d[i] * (1.0f / 32768.0f) * g, q = fabsf(o);
        if (g > 1.0f && q > 0.8f) o = (o > 0 ? 1.0f : -1.0f) * (0.8f + 0.19f * (q - 0.8f) / (q - 0.8f + 0.19f));
        d[i] = (int16_t)(o * 32767.0f);
    }
}

void app_audio(App *a, int16_t *out, int frames) {
    if (frames > APP_BLOCK) frames = APP_BLOCK;
    int16_t tmp[APP_BLOCK * 2];
    pthread_mutex_lock(&a->alock);
    int run = a->running;
    memset(out, 0, (size_t)frames * 4);
    if (run || a->pgain > 0.0f) {
        float pv[P_COUNT]; memcpy(pv, a->patch, sizeof pv);
        synth_render(&a->synth, pv, a->bend, a->xdrive, a->burst, a->mute, out, frames);
        damage_process(&a->dmg, out, frames, a->damage, a->dmgchar);
        float tgt = run ? 1.0f : 0.0f;
        if (a->pgain != tgt) { fade(out, frames, a->pgain, tgt); a->pgain = tgt; }
        master_gain(out, frames, app_gain_x(a));
        rec_push(&a->rec, out, frames);               /* grava o mix FINAL (sem a gravacao que esta tocando) */
    }
    if (a->player.active) {
        play_pull(&a->player, tmp, frames);
        float wg = a->wavvol * 1.25f;                 /* 0.8 = 100% */
        for (int i = 0; i < frames * 2; i++) {
            int v = (int)out[i] + (int)((float)tmp[i] * wg);
            out[i] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
        }
    }
    pthread_mutex_unlock(&a->alock);
}

void app_pump(App *a) {
    pthread_mutex_lock(&a->flock);
    rec_pump(&a->rec);
    play_pump(&a->player);
    pthread_mutex_unlock(&a->flock);
}

/* ---------------- gravacao ---------------- */
static void rec_stop(App *a) {
    pthread_mutex_lock(&a->flock);
    pthread_mutex_lock(&a->alock);
    a->rec.active = 0;                                /* a thread de audio para de empurrar */
    pthread_mutex_unlock(&a->alock);
    if (a->rec.fp) rec_close(&a->rec);                /* esvazia o anel e corrige o cabecalho */
    pthread_mutex_unlock(&a->flock);
    app_refresh_files(a);
}

int app_rec_toggle(App *a) {
    if (a->rec.fp) { rec_stop(a); a->fsel = 0; return 0; }
    mkdir(a->recdir, 0777);
    pthread_mutex_lock(&a->flock);
    pthread_mutex_lock(&a->alock);
    int r = rec_open(&a->rec, a->recdir, SYN_RATE, a->rec_ring);
    pthread_mutex_unlock(&a->alock);
    pthread_mutex_unlock(&a->flock);
    return r;
}

float app_rec_seconds(const App *a) { return a->rec.fp ? rec_seconds(&a->rec) : 0.0f; }

/* ---------------- arquivos ---------------- */
static void file_path(const App *a, char *out, size_t n, const char *name) { snprintf(out, n, "%s/%s", a->recdir, name); }

static int cmp_file(const void *x, const void *y) {          /* mais novo primeiro; empate = nome */
    const AppFile *p = x, *q = y;
    if (p->mtime != q->mtime) return p->mtime < q->mtime ? 1 : -1;
    return strcmp(q->name, p->name);
}

void app_refresh_files(App *a) {
    a->nfiles = 0;
    DIR *d = opendir(a->recdir);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) && a->nfiles < APP_MAX_FILES) {
            size_t n = strlen(e->d_name);
            if (n < 5 || strcasecmp(e->d_name + n - 4, ".wav") || n >= APP_NAME_MAX) continue;
            AppFile *f = &a->files[a->nfiles++];
            memcpy(f->name, e->d_name, n + 1);
            char p[360]; struct stat st; file_path(a, p, sizeof p, f->name);
            f->mtime = stat(p, &st) == 0 ? (long long)st.st_mtime : 0;
            uint32_t rate; if (rec_wav_info(p, &rate, &f->secs) != 0) f->secs = 0;
        }
        closedir(d);
        qsort(a->files, (size_t)a->nfiles, sizeof a->files[0], cmp_file);
    }
    if (a->fsel >= a->nfiles) a->fsel = a->nfiles ? a->nfiles - 1 : 0;
}

static int is_recording(const App *a, const char *name) {
    if (!a->rec.fp) return 0;
    char p[360]; file_path(a, p, sizeof p, name);
    return strcmp(p, a->rec.path) == 0;
}

int app_selected_path(App *a, char *out, size_t n) {
    if (a->fsel < 0 || a->fsel >= a->nfiles || is_recording(a, a->files[a->fsel].name)) return 0;
    file_path(a, out, n, a->files[a->fsel].name);
    return 1;
}

void app_play_stop(App *a) {
    pthread_mutex_lock(&a->flock);
    pthread_mutex_lock(&a->alock);
    a->player.active = 0;
    pthread_mutex_unlock(&a->alock);
    play_close(&a->player);
    pthread_mutex_unlock(&a->flock);
}

void app_play_toggle(App *a) {
    char p[360];
    if (!app_selected_path(a, p, sizeof p)) return;
    int same = a->player.fp && strcmp(a->play_name, a->files[a->fsel].name) == 0;
    app_play_stop(a);
    if (same) return;
    pthread_mutex_lock(&a->flock);
    pthread_mutex_lock(&a->alock);
    if (play_open(&a->player, p, a->play_ring) == 0) snprintf(a->play_name, sizeof a->play_name, "%s", a->files[a->fsel].name);
    pthread_mutex_unlock(&a->alock);
    play_pump(&a->player);
    pthread_mutex_unlock(&a->flock);
}

int app_delete(App *a) {
    char p[360];
    if (!app_selected_path(a, p, sizeof p)) return 0;
    if (a->player.fp && strcmp(a->play_name, a->files[a->fsel].name) == 0) app_play_stop(a);
    int ok = remove(p) == 0;
    app_refresh_files(a);
    return ok;
}

int app_rename(App *a, const char *in) {
    char op[360];
    if (!app_selected_path(a, op, sizeof op)) return 0;
    char nm[24]; size_t k = 0;                                    /* mesmas regras do 3DS: ASCII, 15 letras */
    for (size_t i = 0; in[i] && k < 15; i++) {
        unsigned char c = (unsigned char)in[i];
        if (c < 32 || c > 126) continue;
        if (strchr("\\/:*?\"<>|", c)) c = '_';
        nm[k++] = (char)c;
    }
    while (k > 0 && (nm[k - 1] == ' ' || nm[k - 1] == '.')) k--;
    size_t st0 = 0; while (st0 < k && (nm[st0] == ' ' || nm[st0] == '.')) st0++;
    if (k <= st0) return 0;
    memmove(nm, nm + st0, k - st0); nm[k - st0] = 0;
    const char *old = a->files[a->fsel].name;
    char fn[48], np[360]; struct stat st;
    snprintf(fn, sizeof fn, "%s.wav", nm);
    if (strcmp(fn, old) == 0) return 1;
    int same_ci = strcasecmp(fn, old) == 0;
    file_path(a, np, sizeof np, fn);
    for (int n = 2; !same_ci && stat(np, &st) == 0 && n < 100; n++) {
        snprintf(fn, sizeof fn, "%s-%d.wav", nm, n); file_path(a, np, sizeof np, fn);
    }
    if (a->player.fp && strcmp(a->play_name, old) == 0) app_play_stop(a);
    if (rename(op, np) != 0) return 0;
    app_refresh_files(a);
    for (int i = 0; i < a->nfiles; i++) if (strcmp(a->files[i].name, fn) == 0) a->fsel = i;
    return 1;
}

/* ---------------- tarefas periodicas (thread da tela) ---------------- */
void app_tick(App *a, long long now_ms) {
    static const int am_ms[4] = { 0, 10000, 20000, 40000 };
    if (!a->automut || !a->running) a->mut_t = now_ms;
    else if (now_ms - a->mut_t >= am_ms[a->automut]) { a->mut_t = now_ms; app_mutate(a); }
    if (a->player.fp && !a->player.active) app_play_stop(a);
    if (a->rec.error && a->rec.fp) { rec_stop(a); a->rec.error = 1; }
}

void app_background(App *a) {
    pthread_mutex_lock(&a->alock);
    a->running = 0; a->burst = 0; a->mute = 0; a->bend = 0; a->xdrive = 0; a->pgain = 0; a->stick_x = a->stick_y = a->tilt_x = a->tilt_y = 0;
    pthread_mutex_unlock(&a->alock);
    if (a->rec.fp) rec_stop(a);
    app_play_stop(a);
    app_save_settings(a);
}
