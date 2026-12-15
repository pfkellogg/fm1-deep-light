/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com). Built on fm1-base by Charles Vestal (MPL-2.0). */
/* BIG SCREEN DEEP LIGHT: the light displays of 19 sea creatures, from published research (Edith Widder and others),
 * as glowing lights and deep-sea music on the M-VAVE FM-1. This header is the app's half of the contract with the
 * platform. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "BIG SCREEN DEEP LIGHT"
#define APP_SPLASH_RGB RGB(90, 200, 255)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 168u)      /* the sea: the ring and the creature, one canvas */
#define APP_REDRAW                       /* the mirror lost a part: the whole screen again */
void app_redraw(void);

/* the store: settings, the panel's calibration (the platform's) */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

#define APP_FILE_OBJS {{OBJ_SETTINGS, PLAT_FK_SETTINGS, PLAT_FF_READ | PLAT_FF_WRITE, "settings"}}
int app_file_busy(void);
void app_file_changed(uint32_t obj);

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
