/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com) */
/* BIG SCREEN DEEP LIGHT's sound engine (light.c, compiled at -O2, its audio path in RAM). A creature's light score is
 * played by a "player": every flash that has a note starts a glassy bell voice (a soft FM tone with a ringing glass
 * partial), panned to where its light is on the ring, into a deep-sea reverb (the place: reef, twilight zone, midnight
 * zone, abyss). Up to L_NP creatures at once (the deep sea). The players keep the score's clock, so the screen draws the
 * lights at the very moment the notes sound: lt_time. The main loop queues (lt_play, lt_set); the audio interrupt
 * (lt_render) takes what was queued at the start of its next block. */
#pragma once
#include <stdint.h>

#define L_SR 44100.0f
#define L_NV 16u                         /* bell voices */
#define L_NP 4u                          /* players: creatures at once (0: the one on show; 1..3: the deep sea) */

enum { SP_REEF, SP_TWILIGHT, SP_MIDNIGHT, SP_ABYSS, NSPACE };
extern const char *const SPACE_NAME[NSPACE];

typedef struct {
    uint8_t speed;                       /* 0 x1, 1 x1/2, 2 x1/4 (lights and notes slower, the pitch the same) */
    uint8_t down;                        /* octaves lower: 0, 1, 2 */
    uint8_t space;                       /* SP_* */
    uint8_t verb;                        /* how much of the place, 0 .. 20 */
    uint8_t loop;                        /* play again and again */
    uint8_t tone;                        /* 0 .. 20: soft (0) .. glassy (10) .. bright (20) */
} light_conf_t;

void lt_init(void);
void lt_set(const light_conf_t *c);
void lt_play(uint32_t pl, uint32_t cre, float gain);   /* creature cre on player pl, from its start */
void lt_stop(uint32_t pl);               /* the player stops; its bells ring out */
void lt_all_off(void);
void lt_panic(void);
void lt_render(int32_t *lr, uint32_t n, uint32_t master_q12);
int32_t lt_time(uint32_t pl);            /* the player's place in its score (ms), or -1: not playing */
int32_t lt_cre(uint32_t pl);             /* its creature, or -1 */
uint32_t lt_voices(void);                /* bells sounding */
uint32_t lt_level(void);                 /* 0 .. 255, the output's peak lately */
