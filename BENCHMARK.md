# Stage 1 Benchmark Log — `MODE JANK` Ad-Hoc Wi-Fi (FM-1 ↔ FM-1)

Use this sheet while testing `fm1gta_s1.fwsc` across your 3 M-VAVE FM-1 units (press **EDIT** on any unit to view live RSSI, TX/RX, retries, and losses).

## Build Footprint (Verified)
- **Firmware:** `app/build/fm1gta_s1.fwsc` (Identity: `FM-1_18800`, Build `08C5FE1F`)
- **Image:** `175,556 B` (~171 KiB)
- **RAM (`.data+.bss`):** `44,528 B` of `98,304 B` (45%)
- **RAM Code (`.ram_text`):** `3,752 B` of `32,768 B`
- **Pool:** `115,204 B` of `344,064 B` (full 240×240 RGB565 canvas)
- **Wi-Fi DMA Buffers:** `0x1c0b504 / 0x1c0be64` (verified `< 0x01C20000`)
- **Stack:** Own BLE + Own Wi-Fi (`MODE JANK`, open ad-hoc 802.11, zero JieLi blobs)

## Hardware Test Checklist (2–3 FM-1 Units)
- [ ] **Discovery time:** Seconds from power-on until `G1:2P` / `G1:3P` lights up in cyan
- [ ] **Room-scale range (3–5 m):** RSSI (`dBm`), lost/retried frames, visual smoothness of remote cars/peds
- [ ] **Through-wall range (10–15 m):** RSSI (`dBm`), packet loss, interpolation jitter
- [ ] **Audio & LCD coexistence:** Any audio crackle or LCD stutter while 3 units broadcast at 15 Hz?
- [ ] **Cops & Robbers (`KNOB4`):** Siren sync, PvP gunfire tracers, chase feel
- [ ] **Group isolation (`KNOB3`):** Switching one unit to `G2` cleanly separates rooms

## Notes & Takeaways for Stage 2 / Stage 3
- **What worked great:**
- **What broke or felt limited:**
- **Changes to carry forward:**
