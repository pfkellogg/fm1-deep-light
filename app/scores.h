/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com) */
/* BIG SCREEN DEEP LIGHT: the creatures (scores.c, tools/make_scores.py), in key order. */
#pragma once
#include <stdint.h>
#define NCRE 19u                       /* creatures, one a key from the lowest */
#define NCOL 12u                        /* the colours they glow in */
#define NLED 24u                        /* lights round the ring */
enum { K_PLANKTON, K_CRUST, K_JELLY, K_FISH, K_ANGLER, K_OCTOPUS, K_SQUID, K_BOBTAIL, K_VAMPIRE, K_MACHINE, NKIND };
enum { HOW_MEASURED, HOW_PARTLY, HOW_ESTIMATED };
typedef struct { uint16_t t, rise, hold, decay; uint8_t led, col, level; } flash_t;     /* ms; level 1..255 */
typedef struct { uint16_t t, d; uint8_t p, v, led; } note_t;                            /* ms; MIDI note, velocity */
typedef struct {
    const flash_t *fl;
    const note_t *no;
    const char *let;                    /* the light letters: i a O U X, spaces, / */
    const uint16_t *let_t;              /* when each appears (ms) */
    uint16_t nfl, nno, nlet, len;       /* len: the whole display, ms */
    uint8_t kind, how, col;             /* K_*, HOW_*, its own colour (COL_RGB) */
    const char *name, *latin, *light, *where, *howlong, *source;
} creature_t;
extern const creature_t CRE[NCRE];
extern const uint8_t COL_RGB[NCOL][3];
extern const uint16_t COL_NM[NCOL];
