# FM1_GTA — Network Build (Wi-Fi Multiplayer)

Routerless **2–4 Player Wireless Multiplayer** for **FM1_GTA (Out on Parole)** on the **M-VAVE FM-1**, built on [`charlesvestal/fm1-base`](https://github.com/charlesvestal/fm1-base) using its clean-room open-source Wi-Fi stack (`wifi_stack = "own"`, `wifi_jank = true`).

## How Multiplayer Works (`MODE JANK`)
- **Zero router, zero passwords:** Power on 2, 3, or 4 FM-1s running `FM1GTA_NET` (`FM-1_18800`) and they automatically join **Wi-Fi Group 1 (`fm1-jam`, Channel 1)** over 802.11 ad-hoc UDP (port `18700`, 15 Hz sync).
- **Live Remote Players:** Other FM-1s appear directly in Parole City (on foot or in their current vehicle with live paint color and sirens), tagged `P2` (Cyan), `P3` (Magenta), and `P4` (Lime), with edge-of-screen arrows and live dots on the **64×64 City Map** (`HOME`).
- **PvP Gunfire:** Firing your weapon broadcasts live bullet tracers that can hit other players.
- **Cops & Robbers Mode (`KNOB4`):** Turn **KNOB4** on any FM-1 to toggle between **OUTLAW** and **POLICE** (spawns a Cop Cruiser with flashing red/blue siren right beside you so one FM-1 can hunt the others!).
- **Switch Wi-Fi Room (`KNOB3`):** Turn **KNOB3** to switch between JANK Groups `1..9` (shown as `G1:2P` in the top-right badge).

## Build & Flash

```bash
cd network_build
./build.sh          # Compiles app/build/fm1gta_net.fwsc for physical FM-1 units
./build.sh --host   # Compiles host simulator for testing
```
