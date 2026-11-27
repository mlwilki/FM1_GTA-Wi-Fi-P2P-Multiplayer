/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1.h: bridges foma's fm1.h API onto charlesvestal/fm1-base (plat.h + gfx.c) */
#ifndef FM1_H
#define FM1_H

#include <stdint.h>
#include "plat.h"

#define SAMPLE_RATE 44100u
#define KEY_COUNT 27
#define KEY_FIRST_NOTE 53
#define SCREEN_W 240
#define SCREEN_H 240
#define BLACK 0x0000u
#define WHITE 0xFFFFu
#define SETTINGS_MAX 256u
#define POOL PLAT_POOL

enum {
  BTN_OCT_DOWN,
  BTN_OCT_UP,
  BTN_FX,
  BTN_SEL,
  BTN_ENV,
  BTN_LFO,
  BTN_EDIT,
  BTN_GLO,
  BTN_HOME,
  BTN_SAVE,
  BTN_ARP,
  BTN_SEQ,
  BTN_PLAY,
  BTN_REC,
  BTN_COUNT
};

enum {
  ENC_SELECT,
  ENC_ALGORITHM,
  ENC_KNOB1,
  ENC_KNOB2,
  ENC_KNOB3,
  ENC_KNOB4,
  ENC_PRESETS,
  ENC_COUNT
};

enum { FONT_SMALL, FONT_BIG };

static const uint8_t FOMA_TO_B[BTN_COUNT] = {
    B_OCTDN, B_OCTUP, B_FX,   B_SEL, B_ENV, B_LFO, B_EDIT,
    B_GLO,   B_HOME,  B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC,
};
static const uint8_t FOMA_TO_EN[ENC_COUNT] = {
    EN_SELECT, EN_ALGO, EN_K1, EN_K2, EN_K3, EN_K4, EN_PRESET,
};

static uint32_t compat_keys_cur = 0, compat_keys_prev = 0;
static uint32_t compat_btns_cur = 0, compat_btns_prev = 0;
static uint32_t compat_led_keys = 0, compat_led_btns = 0;
static int compat_backlight = 1;

static inline void compat_poll_inputs(void) {
  uint32_t raw_b = plat_buttons();
  uint32_t mapped_b = 0;
  int i;
  for (i = 0; i < BTN_COUNT; i++) {
    if (raw_b & (1u << FOMA_TO_B[i])) mapped_b |= (1u << i);
  }
  compat_keys_prev = compat_keys_cur;
  compat_keys_cur = plat_keys();
  compat_btns_prev = compat_btns_cur;
  compat_btns_cur = mapped_b;
}

static inline uint32_t millis(void) { return plat_ms(); }
static inline uint32_t keys(void) { return compat_keys_cur; }
static inline int key_held(int k) { return (k >= 0 && k < KEY_COUNT) ? (int)((compat_keys_cur >> k) & 1u) : 0; }
static inline int key_pressed(int k) {
  return (k >= 0 && k < KEY_COUNT) ? (int)(((compat_keys_cur & ~compat_keys_prev) >> k) & 1u) : 0;
}
static inline int key_released(int k) {
  return (k >= 0 && k < KEY_COUNT) ? (int)(((compat_keys_prev & ~compat_keys_cur) >> k) & 1u) : 0;
}

static inline uint32_t buttons(void) { return compat_btns_cur; }
static inline int button_held(int b) { return (b >= 0 && b < BTN_COUNT) ? (int)((compat_btns_cur >> b) & 1u) : 0; }
static inline int button_pressed(int b) {
  return (b >= 0 && b < BTN_COUNT) ? (int)(((compat_btns_cur & ~compat_btns_prev) >> b) & 1u) : 0;
}
static inline int button_released(int b) {
  return (b >= 0 && b < BTN_COUNT) ? (int)(((compat_btns_prev & ~compat_btns_cur) >> b) & 1u) : 0;
}

static inline int32_t encoder(int e) {
  return (e >= 0 && e < ENC_COUNT) ? plat_enc(FOMA_TO_EN[e]) : 0;
}

static inline void led_key(int k, int on) {
  if (k < 0 || k >= KEY_COUNT) return;
  if (on) compat_led_keys |= (1u << k);
  else compat_led_keys &= ~(1u << k);
}
static inline void led_button(int b, int on) {
  if (b < 0 || b >= BTN_COUNT) return;
  if (on) compat_led_btns |= (1u << FOMA_TO_B[b]);
  else compat_led_btns &= ~(1u << FOMA_TO_B[b]);
}
static inline void led_backlight(int level) { compat_backlight = level; }
static inline void compat_flush_leds(void) {
  plat_glow(compat_backlight > 0 ? 1 : 0);
  plat_leds(compat_led_btns, compat_led_keys);
}

/* ---- 240x240 RGB565 software canvas mapped onto fm1-base's cv_px[] */
static inline void clear(uint16_t color) { cv_begin(240u, 240u, color); }
static inline void pixel(int x, int y, uint16_t color) {
  if ((uint32_t)x < 240u && (uint32_t)y < 240u) cv_px[(uint32_t)y * 240u + (uint32_t)x] = swap16(color);
}
static inline void rect(int x, int y, int w, int h, uint16_t color) {
  int x1 = x + w, y1 = y + h, xx, yy;
  uint16_t sc = swap16(color);
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x1 > 240) x1 = 240;
  if (y1 > 240) y1 = 240;
  for (yy = y; yy < y1; yy++) {
    uint16_t *row = &cv_px[(uint32_t)yy * 240u];
    for (xx = x; xx < x1; xx++) row[xx] = sc;
  }
}
static inline void frame(int x, int y, int w, int h, uint16_t color) {
  if (w <= 0 || h <= 0) return;
  rect(x, y, w, 1, color);
  rect(x, y + h - 1, w, 1, color);
  rect(x, y, 1, h, color);
  rect(x + w - 1, y, 1, h, color);
}
static inline void line(int x0, int y0, int x1, int y1, uint16_t color) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1;
  int dy = y1 > y0 ? y1 - y0 : y0 - y1;
  int sx = x0 < x1 ? 1 : -1;
  int sy = y0 < y1 ? 1 : -1;
  int err = dx - dy;
  for (;;) {
    pixel(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    int e2 = err << 1;
    if (e2 > -dy) { err -= dy; x0 += sx; }
    if (e2 < dx) { err += dx; y0 += sy; }
  }
}
static inline int text(int x, int y, const char *s, uint16_t color, int font) {
  const felucca_font_t *f = (font == FONT_BIG) ? &FONT_L : &FONT_S;
  cv_text(x, y, f, s, color);
  return x + (int)text_w(f, s);
}
static inline int text_width(const char *s, int font) {
  const felucca_font_t *f = (font == FONT_BIG) ? &FONT_L : &FONT_S;
  return (int)text_w(f, s);
}

/* ---- integer math & audio helpers */
static const int16_t COMPAT_SIN64[65] = {
    0,     804,   1608,  2410,  3212,  4011,  4808,  5602,  6393,  7179,  7962,  8739,  9512,
    10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530, 18204, 18868,
    19519, 20159, 20787, 21403, 22005, 22594, 23170, 23731, 24279, 24811, 25329, 25832, 26319,
    26790, 27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956, 30273, 30571, 30852, 31113,
    31356, 31580, 31785, 31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757, 32767,
};
static inline int32_t sine(uint32_t phase) {
  uint32_t idx = phase >> 24;
  uint32_t q = idx >> 6;
  uint32_t i = idx & 63u;
  int32_t v;
  if (q == 0u) v = COMPAT_SIN64[i];
  else if (q == 1u) v = COMPAT_SIN64[64u - i];
  else if (q == 2u) v = -COMPAT_SIN64[i];
  else v = -COMPAT_SIN64[64u - i];
  return v;
}

static const uint32_t COMPAT_NOTE_C4[12] = {
    25483795u, 26999117u, 28604543u, 30305434u, 32107465u, 34016649u,
    36039355u, 38182339u, 40452766u, 42858173u, 45406614u, 48106592u,
};
static inline uint32_t note_inc(int note) {
  if (note < 0) note = 0;
  if (note > 127) note = 127;
  int oct = note / 12;
  uint32_t base = COMPAT_NOTE_C4[note % 12];
  if (oct > 5) return base << (oct - 5);
  if (oct < 5) return base >> (5 - oct);
  return base;
}

static inline void format_int(char *buf, int32_t v) {
  char tmp[12];
  int i = 0, j = 0;
  uint32_t u;
  if (v < 0) {
    buf[j++] = '-';
    u = (uint32_t)(-(v + 1)) + 1u;
  } else {
    u = (uint32_t)v;
  }
  if (u == 0u) tmp[i++] = '0';
  while (u > 0u) {
    tmp[i++] = (char)('0' + (u % 10u));
    u /= 10u;
  }
  while (i > 0) buf[j++] = tmp[--i];
  buf[j] = 0;
}

static inline int settings_load(void *p, uint32_t n) {
  return plat_store_load(OBJ_SAVE, p, n) == (int)n ? 0 : -1;
}
static inline int settings_save(const void *p, uint32_t n) {
  return plat_store_save(OBJ_SAVE, p, n);
}

void setup(void);
void loop(void);
void audio(int32_t *out, uint32_t frames);

#endif
