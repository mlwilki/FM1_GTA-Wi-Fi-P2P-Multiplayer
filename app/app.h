/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "FM1GTA NET"
#define APP_SPLASH_RGB RGB(56, 189, 248)
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 240u)

enum { OBJ_PANEL, OBJ_BLE, OBJ_WIFI, OBJ_SAVE, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u, 0xDE000u, 0xDA000u, 0xD8000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
