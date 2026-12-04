/* Superficie RGB565 no MESMO formato do 3DS (coluna a coluna, origem embaixo-esquerda).
 * Mantido assim para a arte e as primitivas de desenho rodarem sem mudanca; a conversao
 * para o formato do Android (linha a linha) acontece uma vez, em app_blit(). */
#ifndef SURF_H
#define SURF_H
#include <stdint.h>
typedef struct {
    uint16_t *px;
    int w, h;       /* largura e altura logicas */
} Surf;
#endif
