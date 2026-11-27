/* SPDX-License-Identifier: GPL-3.0-only */
/* app.c: FM1_GTA Stage 1 (fm1-base unity build + MODE JANK routerless Wi-Fi multiplayer) */

#define audio_init gta_audio_init
#include "fm1.h"

#include "world.c"
#include "car.c"
#include "ped.c"
#include "combat.c"
#include "cops.c"
#include "jobs.c"
#include "missions.c"
#include "audio.c"
#include "render.c"
#include "main.c"

#include "net_mp.h"

static uint8_t gta_booted = 0;

void app_init(void) { gta_audio_init(); }

void app_ui_init(void) {
  setup();
  mp_init();
  gta_booted = 1;
}

void app_input_only(void) {
  /* Intentionally empty: main_fm1.c calls app_input_only() in a tight loop
   * between 60Hz frames. Polling compat_poll_inputs() here would overwrite
   * compat_btns_prev/compat_keys_prev before app_frame() runs, swallowing
   * single-frame button_pressed() edges (such as EDIT for the Wi-Fi menu). */
}

void app_frame(void) {
  if (!gta_booted) return;
  compat_poll_inputs();

  /* Handle Wi-Fi menu encoder/button navigation before loop() clears encoders */
  if (game_mode == MODE_PAUSE) {
    mp_menu_input();
  }

  uint32_t prev_ticks = game_ticks;
  cv_begin(240u, 240u, C_BLACK);
  loop();
  mp_tick();
  if (game_ticks != prev_ticks) {
    mp_render_overlay();
    cv_blit(0u, 0u);
    compat_flush_leds();
  }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12) {
  static int32_t tmp[APP_BLOCK * 2u];
  uint32_t i;
  uint32_t frames = n > APP_BLOCK ? APP_BLOCK : n;
  for (i = 0; i < frames * 2u; i++) tmp[i] = 0;
  audio(tmp, frames);
  int32_t g = (int32_t)(master_q12 >> 2);
  for (i = 0; i < frames * 2u; i++) {
    lr[i] = (tmp[i] * g) >> 2;
  }
}

void app_panic(void) { gta_audio_init(); }

void app_say(const char *a, const char *b) {
  (void)a;
  (void)b;
}

#undef audio_init
