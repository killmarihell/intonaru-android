/* Nucleo do app (porte do main.c do 3DS, so noise). C puro: roda no PC (testes) e no Android (JNI).
 *
 * Threads:
 *   audio  -> app_audio()            (so le o estado, sob `alock`)
 *   disco  -> app_pump()             (grava / le WAV, sob `flock`)
 *   tela   -> app_* de acoes, ui_*   (muda o estado, sob `alock` / `flock`)
 * Ordem de trava quando precisar das duas: flock e depois alock. */
#ifndef APP_H
#define APP_H
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
#include "synth.h"
#include "damage.h"
#include "rec.h"

#define APP_BLOCK     512            /* quadros por bloco de audio (multiplo de 64) */
#define APP_NCARDS    30             /* os 30 demonios, iguais aos da CDX-H do 3DS */
#define APP_MAX_FILES 200
#define APP_NAME_MAX  32
#define APP_VERSION   "INTONARUMORI MOBILE 1.0"

enum { AUTOMUT_OFF, AUTOMUT_10, AUTOMUT_20, AUTOMUT_40 };

typedef struct { char name[APP_NAME_MAX]; float secs; long long mtime; } AppFile;

typedef struct {
    /* ---- som ---- */
    Synth  synth;
    float  patch[P_COUNT];
    int    preset;               /* 0..15 ou -1 */
    int    demon;                /* demonio mostrado (0..29) ou -1 */
    int    card;                 /* card carregado (0..59) ou -1 (SUMMON) */
    int    modified;
    int    xid, yid;             /* parametros do pad XY */
    volatile int running;        /* START/STOP; abre parado */
    volatile int burst, mute;
    volatile float bend, xdrive; /* stick virtual (-1..1), no lugar do circle pad */
    float  pgain;                /* fade de start/stop (so a thread de audio) */
    Damage dmg;

    /* ---- ajustes (salvos em settings.dat) ---- */
    float  smooth;               /* 0..1 */
    int    spring, lite, automut;
    float  damage, dmgchar;      /* 0..1 */
    int    stickmode;            /* STICK: bit 0 = toque na tela, bit 1 = inclinacao (0 = desligado) */
    int    latch;                /* BURST/MUTE: 0 segurar, 1 travar com um toque */
    int    screen_on, vibrate;   /* usados pelo Android */
    float  stick_x, stick_y, tilt_x, tilt_y;   /* -1..1; app_analog() combina em bend/xdrive */
    float  gain;                 /* 0..1 -> 0..200% no mix final (0.5 = 100%) */
    float  wavvol;               /* 0..1 volume de reproducao das gravacoes */

    /* ---- gravacao / reproducao ---- */
    char   dir[256], recdir[300];
    Rec    rec;
    int16_t rec_ring[REC_RING_FRAMES * 2];
    Player player;
    int16_t play_ring[PLAY_RING_FRAMES * 2];
    char   play_name[APP_NAME_MAX];
    AppFile files[APP_MAX_FILES];
    int    nfiles, fsel;

    pthread_mutex_t alock, flock;
    uint32_t rng;
    long long mut_t;             /* ms do ultimo AUTO-MUT */
} App;

void app_init(App *a, const char *data_dir, uint32_t seed);
void app_audio(App *a, int16_t *out, int frames);   /* estereo intercalado; frames <= APP_BLOCK, multiplo de 64 */
void app_pump(App *a);
void app_tick(App *a, long long now_ms);            /* AUTO-MUT, fim de reproducao, erro de gravacao */
void app_background(App *a);                        /* app saiu da tela: para o som, fecha a gravacao, salva ajustes */

void app_toggle_run(App *a);
void app_load_card(App *a, int k);                  /* 0..29 */
void app_step_card(App *a, int dir);                /* anterior / proximo */
void app_mutate(App *a);
void app_summon(App *a);
void app_card_name(int k, char *out, size_t n);
int  app_card_demon(int k);

int  app_rec_toggle(App *a);                        /* 0 = ok */
float app_rec_seconds(const App *a);
void app_refresh_files(App *a);
void app_play_toggle(App *a);                       /* arquivo selecionado */
void app_play_stop(App *a);
int  app_delete(App *a);                            /* arquivo selecionado; 1 = apagou */
int  app_rename(App *a, const char *newname);       /* arquivo selecionado; 1 = ok */
int  app_selected_path(App *a, char *out, size_t n);/* 1 = ha arquivo (e ele nao esta sendo gravado) */

void app_analog(App *a);                            /* STICK + inclinacao -> bend / xdrive */
float app_gain_x(const App *a);                     /* multiplicador 0..2 */
void app_save_settings(App *a);
void app_load_settings(App *a);
#endif
