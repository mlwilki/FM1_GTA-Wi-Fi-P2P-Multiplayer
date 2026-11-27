/* SPDX-License-Identifier: GPL-3.0-only */
/* net_mp.h: Real-time 4-Player Wi-Fi Multiplayer for FM1_GTA using fm1-base MODE JANK (routerless ad-hoc UDP!) */
#ifndef NET_MP_H
#define NET_MP_H

#include "oop.h"

#define MP_PORT 18700u
#define MP_MAX_REMOTE 3
#define MP_MAGIC0 'G'
#define MP_MAGIC1 'T'
#define MP_MAGIC2 'A'
#define MP_MAGIC3 '1'

#define MPF_FIRING 1u
#define MPF_SIREN  2u
#define MPF_HORN   4u
#define MPF_COP    8u

typedef struct {
  uint8_t active;
  uint32_t uid;
  uint32_t last_ms;
  int32_t x, y;     /* interpolated display pos */
  int32_t tx, ty;   /* latest network target pos */
  uint8_t ang;
  uint8_t car_model; /* 0xFF = on foot */
  uint16_t car_paint;
  uint8_t weapon;
  uint8_t heat;
  uint8_t hp;
  uint8_t flags;
  uint8_t prev_fire;
} RemotePlayer;

static RemotePlayer mp_peers[MP_MAX_REMOTE];
static uint8_t mp_udp_open = 0;
static uint8_t mp_group = 1;
static uint8_t mp_cop_role = 0;
static uint16_t mp_seq = 0;
static uint32_t mp_last_tx = 0;
static uint32_t mp_tx_cnt = 0, mp_rx_cnt = 0;

static const uint16_t MP_COLORS[MP_MAX_REMOTE] = {
    RGB(56, 224, 255),  /* P2: Neon Cyan */
    RGB(255, 76, 210),  /* P3: Hot Magenta */
    RGB(120, 255, 88),  /* P4: Electric Lime */
};

static uint32_t mp_u32_get(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
static void mp_u32_put(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v >> 24);
  p[1] = (uint8_t)(v >> 16);
  p[2] = (uint8_t)(v >> 8);
  p[3] = (uint8_t)v;
}

static void mp_udp_rx(void *ctx, uint32_t src_ip, uint16_t src_port, const uint8_t *p, uint32_t n, int64_t at_us) {
  (void)ctx;
  (void)src_port;
  (void)at_us;
  if (n < 28u) return;
  if (p[0] != MP_MAGIC0 || p[1] != MP_MAGIC1 || p[2] != MP_MAGIC2 || p[3] != MP_MAGIC3) return;

  uint32_t uid = mp_u32_get(p + 4);
  uint32_t my_ip = plat_wifi_addr();
  if (uid == 0u || uid == my_ip || src_ip == my_ip) return;

  int i, slot = -1;
  for (i = 0; i < MP_MAX_REMOTE; i++) {
    if (mp_peers[i].active && mp_peers[i].uid == uid) {
      slot = i;
      break;
    }
  }
  if (slot < 0) {
    for (i = 0; i < MP_MAX_REMOTE; i++) {
      if (!mp_peers[i].active) {
        slot = i;
        break;
      }
    }
  }
  if (slot < 0) return;

  RemotePlayer *rp = &mp_peers[slot];
  int32_t nx = (int32_t)mp_u32_get(p + 8);
  int32_t ny = (int32_t)mp_u32_get(p + 12);
  if (!rp->active) {
    rp->active = 1;
    rp->uid = uid;
    rp->x = nx;
    rp->y = ny;
    rp->prev_fire = 0;
    hud_msg("PLAYER JOINED PAROLE CITY!", 60);
    audio_sfx(SFX_PICKUP);
  }
  rp->tx = nx;
  rp->ty = ny;
  rp->ang = p[16];
  rp->car_model = p[17];
  rp->car_paint = (uint16_t)(((uint16_t)p[18] << 8) | p[19]);
  rp->weapon = p[20];
  rp->heat = p[21];
  rp->hp = p[22];
  rp->flags = p[23];
  rp->last_ms = millis();
  mp_rx_cnt++;

  /* Spawn remote gunfire tracer if remote player just fired! */
  if ((rp->flags & MPF_FIRING) && !rp->prev_fire) {
    int bi;
    for (bi = 0; bi < MAX_BULLETS; bi++) {
      if (!bullets[bi].used) {
        bullets[bi].used = 1;
        bullets[bi].owner = -1;
        bullets[bi].x = rp->x + sin256(rp->ang);
        bullets[bi].y = rp->y - cos256(rp->ang);
        bullets[bi].vx = (sin256(rp->ang) * 440) >> 8;
        bullets[bi].vy = (-cos256(rp->ang) * 440) >> 8;
        bullets[bi].dmg = 18;
        bullets[bi].life = 14;
        if (dist_fp(rp->x, rp->y, peds[PLAYER].x, peds[PLAYER].y) < 10000) {
          audio_sfx(SFX_PISTOL);
        }
        break;
      }
    }
  }
  rp->prev_fire = (uint8_t)(rp->flags & MPF_FIRING);
}

static void mp_init(void) {
  int i;
  for (i = 0; i < MP_MAX_REMOTE; i++) mp_peers[i].active = 0;
  mp_udp_open = 0;
  mp_group = 1;
  mp_cop_role = 0;
  mp_tx_cnt = mp_rx_cnt = 0;
  /* Start routerless FM-1-to-FM-1 ad-hoc Wi-Fi on Group 1 (Channel 1: fm1-jam)! */
  plat_wifi_set_group(mp_group);
  plat_wifi_mode(WIFI_MODE_JANK);
}

static int mp_active_count(void) {
  int i, c = 0;
  for (i = 0; i < MP_MAX_REMOTE; i++)
    if (mp_peers[i].active) c++;
  return c;
}

static void mp_tick(void) {
  int i;
  uint32_t now = millis();

  /* Cycle JANK Wi-Fi Group 1..9 with KNOB3 */
  {
    int32_t k3 = encoder(ENC_KNOB3);
    if (k3 != 0) {
      int ng = (int)mp_group + (k3 > 0 ? 1 : -1);
      if (ng < 1) ng = 9;
      if (ng > 9) ng = 1;
      mp_group = (uint8_t)ng;
      plat_wifi_set_group(mp_group);
      char m[32];
      str_copy(m, "WIFI GROUP ", sizeof(m));
      str_cat_int(m, mp_group, sizeof(m));
      hud_msg(m, 45);
      audio_sfx(SFX_UI);
    }
  }

  /* Toggle Cops & Robbers role with KNOB4 (spawns a Cop Cruiser right beside you!) */
  {
    int32_t k4 = encoder(ENC_KNOB4);
    if (k4 != 0 && game_mode == MODE_PLAY) {
      mp_cop_role = (uint8_t)!mp_cop_role;
      if (mp_cop_role) {
        Ped *pl = &peds[PLAYER];
        pl->shirt = RGB(36, 72, 186);
        int ci = car_spawn(CAR_COP, pl->x + 600, pl->y, pl->ang, AI_PARKED, car_random_paint(CAR_COP));
        if (ci >= 0) cars[ci].flags |= CF_SIREN;
        hud_msg("ROLE: POLICE (CRUISER SPAWNED!)", 60);
      } else {
        peds[PLAYER].shirt = RGB(240, 148, 38);
        hud_msg("ROLE: OUTLAW", 50);
      }
      audio_sfx(SFX_SIREN_BLIP);
    }
  }

  /* Open UDP port once JANK IP (169.254.x.y) is up */
  if (!mp_udp_open && plat_wifi_addr() != 0u) {
    if (plat_net_udp_open(MP_PORT, mp_udp_rx, 0) == 0) {
      mp_udp_open = 1;
    }
  }

  /* Interpolate remote players & expire stale ones (>4s) */
  for (i = 0; i < MP_MAX_REMOTE; i++) {
    RemotePlayer *rp = &mp_peers[i];
    if (!rp->active) continue;
    if (now - rp->last_ms > 4000u) {
      rp->active = 0;
      hud_msg("PLAYER LEFT SESSION", 45);
      continue;
    }
    rp->x += (rp->tx - rp->x) >> 1;
    rp->y += (rp->ty - rp->y) >> 1;
  }

  /* Broadcast local player state at ~15 Hz (every 66 ms) */
  if (mp_udp_open && (now - mp_last_tx >= 66u)) {
    uint8_t pkt[28];
    Ped *pl = &peds[PLAYER];
    uint8_t cm = 0xFFu;
    uint16_t cp = 0;
    uint8_t fl = mp_cop_role ? MPF_COP : 0u;
    if (pl->car >= 0 && pl->car < MAX_CARS && cars[pl->car].used) {
      cm = cars[pl->car].model;
      cp = cars[pl->car].paint;
      if (cars[pl->car].flags & CF_SIREN) fl |= MPF_SIREN;
      if (cars[pl->car].flags & CF_HORN) fl |= MPF_HORN;
    }
    if (button_held(BTN_PLAY) || key_held(26)) fl |= MPF_FIRING;

    pkt[0] = MP_MAGIC0; pkt[1] = MP_MAGIC1; pkt[2] = MP_MAGIC2; pkt[3] = MP_MAGIC3;
    mp_u32_put(pkt + 4, plat_wifi_addr());
    mp_u32_put(pkt + 8, (uint32_t)pl->x);
    mp_u32_put(pkt + 12, (uint32_t)pl->y);
    pkt[16] = pl->ang;
    pkt[17] = cm;
    pkt[18] = (uint8_t)(cp >> 8);
    pkt[19] = (uint8_t)(cp & 0xFFu);
    pkt[20] = pl->weapon;
    pkt[21] = (uint8_t)(heat > 0 ? heat : 0);
    pkt[22] = (uint8_t)(pl->health > 0 ? pl->health : 0);
    pkt[23] = fl;
    pkt[24] = (uint8_t)(mp_seq >> 8);
    pkt[25] = (uint8_t)(mp_seq & 0xFFu);
    pkt[26] = mp_group;
    pkt[27] = 0;
    mp_seq++;
    mp_last_tx = now;
    if (plat_net_udp_send(MP_PORT, 0xFFFFFFFFu, MP_PORT, pkt, sizeof(pkt)) == 0) {
      mp_tx_cnt++;
    }
  }
}

/* Draw remote players in 2.5D world, on the City Map, and show live Wi-Fi telemetry on Pause/HUD! */
static void mp_render_overlay(void) {
  int i;
  if (game_mode == MODE_TITLE) {
    char nb[32];
    int j = plat_wifi_jank();
    str_copy(nb, "WIFI JANK G", sizeof(nb));
    str_cat_int(nb, mp_group, sizeof(nb));
    str_cat(nb, j >= 0 ? " READY" : " INIT", sizeof(nb));
    text(58, 108, nb, RGB(110, 238, 130), FONT_SMALL);
    return;
  }

  if (game_mode == MODE_MAP) {
    for (i = 0; i < MP_MAX_REMOTE; i++) {
      RemotePlayer *rp = &mp_peers[i];
      if (!rp->active) continue;
      int mx = 24 + (rp->x >> 11) * 3;
      int my = 24 + (rp->y >> 11) * 3;
      rect(mx - 2, my - 2, 5, 5, MP_COLORS[i]);
      frame(mx - 3, my - 3, 7, 7, WHITE);
    }
    return;
  }

  if (game_mode == MODE_PAUSE) {
    /* Live Wi-Fi MODE JANK Telemetry Panel */
    struct plat_wifi_quality q;
    int qok = plat_wifi_quality(&q);
    uint32_t ip = plat_wifi_addr();
    char b[40];
    rect(24, 120, 192, 84, RGB(10, 14, 22));
    frame(24, 120, 192, 84, RGB(56, 224, 255));
    str_copy(b, "JANK G", sizeof(b));
    str_cat_int(b, mp_group, sizeof(b));
    str_cat(b, " PEERS:", sizeof(b));
    str_cat_int(b, mp_active_count(), sizeof(b));
    str_cat(b, " (", sizeof(b));
    str_cat_int(b, plat_wifi_jank(), sizeof(b));
    str_cat(b, ")", sizeof(b));
    text(30, 124, b, RGB(56, 224, 255), FONT_SMALL);

    str_copy(b, "IP:", sizeof(b));
    if (ip) {
      str_cat_int(b, (int32_t)((ip >> 24) & 255u), sizeof(b)); str_cat(b, ".", sizeof(b));
      str_cat_int(b, (int32_t)((ip >> 16) & 255u), sizeof(b)); str_cat(b, ".", sizeof(b));
      str_cat_int(b, (int32_t)((ip >> 8) & 255u), sizeof(b)); str_cat(b, ".", sizeof(b));
      str_cat_int(b, (int32_t)(ip & 255u), sizeof(b));
    } else {
      str_cat(b, "STARTING", sizeof(b));
    }
    text(30, 142, b, RGB(180, 196, 214), FONT_SMALL);

    str_copy(b, "TX:", sizeof(b));
    str_cat_int(b, (int32_t)mp_tx_cnt, sizeof(b));
    str_cat(b, " RX:", sizeof(b));
    str_cat_int(b, (int32_t)mp_rx_cnt, sizeof(b));
    text(30, 160, b, RGB(110, 238, 130), FONT_SMALL);

    str_copy(b, "RSSI:", sizeof(b));
    str_cat_int(b, qok ? q.rssi : 0, sizeof(b));
    str_cat(b, " LOST:", sizeof(b));
    str_cat_int(b, qok ? q.lost : 0, sizeof(b));
    text(30, 178, b, RGB(248, 198, 66), FONT_SMALL);
    return;
  }

  if (cut_kind != CUT_NONE) return;

  /* Draw remote players in the 2.5D world */
  for (i = 0; i < MP_MAX_REMOTE; i++) {
    RemotePlayer *rp = &mp_peers[i];
    if (!rp->active) continue;
    int sx = 120 + (int)(((rp->x - cam_x) * cam_zoom) >> 14);
    int sy = 120 + (int)(((rp->y - cam_y) * cam_zoom) >> 14);
    uint16_t tag_c = MP_COLORS[i];

    if (sx < 6 || sx > 234 || sy < 26 || sy > 210) {
      int ax = sx < 8 ? 8 : (sx > 231 ? 231 : sx);
      int ay = sy < 28 ? 28 : (sy > 209 ? 209 : sy);
      rect(ax - 3, ay - 3, 7, 7, tag_c);
      frame(ax - 4, ay - 4, 9, 9, WHITE);
      continue;
    }

    if (rp->car_model < CAR_MODELS) {
      int ang = rp->ang;
      int32_t fx = sin256(ang), fy = -cos256(ang);
      int32_t rx = cos256(ang), ry = sin256(ang);
      int hw = 6, hl = 11;
      int x0 = sx + ((fx * hl - rx * hw) >> 8), y0 = sy + ((fy * hl - ry * hw) >> 8);
      int x1 = sx + ((fx * hl + rx * hw) >> 8), y1 = sy + ((fy * hl + ry * hw) >> 8);
      int x2 = sx + ((-fx * hl + rx * hw) >> 8), y2 = sy + ((-fy * hl + ry * hw) >> 8);
      int x3 = sx + ((-fx * hl - rx * hw) >> 8), y3 = sy + ((-fy * hl - ry * hw) >> 8);
      draw_filled_quad(x0, y0, x1, y1, x2, y2, x3, y3, rp->car_paint ? rp->car_paint : tag_c);
      if (rp->flags & MPF_SIREN) {
        uint16_t lc = ((game_ticks >> 2) & 1u) ? RGB(255, 36, 36) : RGB(36, 128, 255);
        rect(sx - 3, sy - 1, 6, 3, lc);
      }
    } else {
      rect(sx - 3, sy - 2, 7, 5, (rp->flags & MPF_COP) ? RGB(36, 72, 186) : tag_c);
      rect(sx - 2, sy - 2, 4, 4, RGB(235, 194, 160));
      int bx = sx + ((sin256(rp->ang) * 6) >> 8);
      int by = sy - ((cos256(rp->ang) * 6) >> 8);
      line(sx, sy, bx, by, WHITE);
    }
    {
      char tag[4] = {'P', (char)('2' + i), 0, 0};
      text(sx - 6, sy - 18, tag, tag_c, FONT_SMALL);
    }
  }

  /* Compact Wi-Fi MP badge in top-right HUD corner */
  {
    int np = mp_active_count();
    char b[16];
    str_copy(b, "G", sizeof(b));
    str_cat_int(b, mp_group, sizeof(b));
    str_cat(b, ":", sizeof(b));
    str_cat_int(b, np + 1, sizeof(b));
    str_cat(b, "P", sizeof(b));
    rect(180, 24, 58, 16, RGB(14, 18, 28));
    frame(180, 24, 58, 16, np > 0 ? RGB(56, 224, 255) : RGB(60, 72, 92));
    text(184, 24, b, np > 0 ? RGB(56, 224, 255) : RGB(140, 154, 175), FONT_SMALL);
  }
}

#endif
