<p align="center">
  <img src="assets/banner.jpg" alt="ViceTuner — GTA VI FPS Unlocker, Frame Generation, PS5 ReShade & Live Tuner" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/HSgod/ps5-fpsunlocker-gta6/releases/latest"><img src="https://img.shields.io/github/v/release/HSgod/ps5-fpsunlocker-gta6?style=flat-square&color=ff3b9a&label=version" alt="Latest Version" /></a>
  <a href="https://github.com/HSgod/ps5-fpsunlocker-gta6/releases"><img src="https://img.shields.io/github/downloads/HSgod/ps5-fpsunlocker-gta6/total?style=flat-square&color=ff8a2b&label=downloads" alt="Total Downloads" /></a>
  <img src="https://img.shields.io/badge/PS5%20Base%2FSlim%2FPro-jailbroken-22d3ee?style=flat-square" alt="PS5 Base/Slim/Pro jailbroken" />
  <a href="https://github.com/HSgod/ps5-fpsunlocker-gta6/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/HSgod/ps5-fpsunlocker-gta6/build.yml?branch=main&style=flat-square&label=build%20%26%20tests" alt="Build and Tests" /></a>
  <a href="https://discord.gg/Gv3dtgbc8"><img src="https://img.shields.io/badge/Discord-Join-5865f2?style=flat-square&logo=discord&logoColor=white" alt="Discord" /></a>
</p>

# ViceTuner *(formerly GTA VI FPS Unlocker)*

An all-in-one `.elf` runtime payload for jailbroken **PlayStation 5** & **PS5 Pro** consoles combining our **GTA VI FPS Unlocker**, native **PS5 GPU Frame Generation & VRR LFC**, **120 Hz auto-negotiation**, **PS5 ReShade**, **Live Camera FOV & 21:9/32:9 Ultrawide**, **Anti-Downgrade toggles**, **Dynamic Weather**, and an embedded **Web UI (`http://<PS5-IP>:6160`)**—all in a single payload, without modifying any game files on disk.

## Features

| Feature | What you get in-game |
|---|---|
| **FPS Unlocker, DRS & 120 Hz** | Unlock 30 FPS up to `40 / 60 FPS` (or `30 -> 60` / `40 -> 80 FPS` with FrameGen) with exact 1.0x `fwTimer` speed, custom `TAA2U` (Base PS5) / `PSSR` (PS5 Pro) render scale (`res_pct`), **Live Dynamic Resolution Scaling (`drs`)**, `1080p`/`1440p` output, automatic HDMI 120 Hz with 60 Hz fallback, **automatic 120 FPS in Pause/Map menus** (across FG, VRR LFC, and native modes), `pro_highres`/`base_highres`, zero-cost AOB fallback, and `CE-108255-1` close-game fix. |
| **Native Frame Generation (`fg=1`) & VRR LFC (`lfc=1`)** | 100% native PS5 GPU compute shader (`gfx1013`, ~32 MB RAM) doubling **30 -> 60 FPS** or **40 -> 80 FPS** on 60 Hz, 120 Hz, and VRR displays (both HDR & SDR) with **FSR 3-style Depth-aware 5-tap MV Dilation**, **Depth Disocclusion Guard**, **2x2 neighborhood temporal motion validation**, **Camera-Pan Relaxation**, **Depth-aware ATW** (with live ON/OFF toggle), crisp binary selection with sub-pixel 4-tap bilinear sampling, **VRR LFC** (`lfc=1`: flip-rate frame repeating on 120 Hz VRR down to ~22 FPS, no GPU cost or extra RAM), live **FrameGen / VRR LFC** switching, HUD/minimap/subtitle guards, and self-correcting 60 Hz VBlank phase lock. *(Allow ~15–20 seconds after loading into gameplay for FG pacing to lock in.)* |
| **Web UI (`:6160`), Telemetry & Media Tile** | Minimalist PS5-style Web UI (`http://<PS5-IP>:6160`) with **hardware-filtered PS5 Fat/Slim & Pro presets**, **Live Frame-Time Graph**, **CPU/SoC temperatures**, **hardware & mod-conflict diagnostics**, DualSense-friendly `−`/`+` steppers, and a PS5 home Media Tile shortcut. Automatically migrates legacy `/data/gtavi-unlockfps/fps.txt`. |
| **PS5 ReShade & Live Telemetry** | Real-time PostFX calibration—not just simple color tints. Switch between **16 zero-flicker Timecycle profiles** (*Stock, Vice City Neon, Crisp & Clear, Filmic Cinema, Clear Night, Miami Sunset, OLED True Black, Natural Daylight, Gritty Liberty, Neo-Noir B&W, Cyberpunk 2084, 80s VHS Retro, Tropical HDR, Teal & Orange, Vintage Sepia, Emerald Cinema*) and fine-tune **Saturation, Exposure, Color Temperature, and Bloom** plus **4 toggles** (*Vignette, Film Grain, Chromatic Aberration, Lens Distortion*)—all persisted in `config.txt`—alongside a **Live FPS counter**. |
| **Live Camera & World Controls** | Adjust camera FOV (`0.70x–1.40x`) and **21:9 / 32:9 Ultrawide** simultaneously live, toggle **Anti-Downgrade** (Sky Fix, LOD Lock, Action-Mode Quality Lock), and control **Dynamic Weather** (`weather_fix=1..5`: chapter-aware `Auto` or seasonal cycles `Foggy / Rainy / Sunny / Stormy` — transitions gradually over a few minutes, not instant). |

## Requirements & Compatibility

* Jailbroken PlayStation 5 or PS5 Pro
* **Grand Theft Auto VI (`PPSA01547`, `PPSA29660`, `PPSA38500` — `v01.002.001` & `v01.002.002`)**
* **Cave-safe & `CheatRunner` compatible:** Since `v2.1.0`, the FrameGen / LFC runtime relocates into a clean game-private `.prx` tail (`libc.prx`) and all small `eboot.bin` hooks sit above `0x8f6a800` with clean-cave guards (clear of `CheatRunner`'s `0x8f69300–0x8f6a7b0` region and safer alongside other patches). For best stability, avoid stacking duplicate FPS / 120 Hz / Weather patches from `VI-Patch` or PS Patch System, as ViceTuner already includes them in one payload.

## Download

* **Direct download:** Grab the latest prebuilt `ViceTuner_v*.elf` from [**Releases**](https://github.com/HSgod/ps5-fpsunlocker-gta6/releases/latest).
* **PS5 Payload Manager (auto-updates):**
  1. Open **PS5 Payload Manager** -> **Settings** -> enable **Multiple Payload Sources**.
  2. Go to **Manage Sources** -> **+ Add Source**.
  3. Paste:
     ```
     https://raw.githubusercontent.com/HSgod/ps5-fpsunlocker-gta6/main/repo.json
     ```

## Usage

1. Send `ViceTuner_v*.elf` to your PS5 via **PS5 Payload Manager** (PLDMGR), `etaHEN`, or `elfldr` (port `9021`).
2. A PS5 notification appears with your Web UI address: **`ViceTuner v2.1.0` / `Ready at http://<PS5-IP>:6160`**.
3. Open `http://<PS5-IP>:6160` on your phone, PC, or PS5 browser (`http://127.0.0.1:6160`) to adjust boot options (**Performance** tab) before launching GTAVI *(or edit `/data/vicetuner/config.txt` directly)*.
4. Launch **GTAVI** *(start the payload **before** launching the game so 120 Hz negotiation, Frame Generation, `TAA2U`/`PSSR` scaling, and boot quality tweaks apply before init)*.
5. Use the **Performance**, **Visual Presets**, **ReShade**, and **Camera & World** tabs live in-game—most options apply instantly without restarting. Sending the payload again automatically replaces any running daemon instance.

## Configuration & Presets

Settings are stored in `/data/vicetuner/config.txt` *(existing `/data/gtavi-unlockfps/fps.txt` configs are migrated automatically on first run)*.

* **[SETUP.md](SETUP.md)** — full list of all config options, `res_pct` resolution reference table, and memory limit guide.
* **[SETTINGS.md](SETTINGS.md)** — ready-to-use presets for **PS5 Fat/Slim** & **PS5 Pro** and how to combine `output_res` with `res_pct`.

Logs are saved to `/data/vicetuner/vicetuner.log`.

## Frame Generation (Experimental)

<p align="center">
  <img src="assets/fg_how_it_works.svg" alt="How ViceTuner Frame Generation Works" width="100%" />
</p>

Enable **`fg=1`** in the Web UI (**Performance** tab) or config file to double your target framerate natively on the PS5 GPU (**30 -> 60 FPS** or **40 -> 80 FPS**).

* **Lower input latency than stock 30 FPS @ 60 Hz:** Forward extrapolation (`N -> N+0.5`) combined with 120 Hz HDMI scanout (`8.3 ms`) and CPU-side pacing avoids the +1 frame latency penalty of traditional frame interpolation—presenting real frames immediately without holding them back.
* **VRR LFC (`lfc=1`, replaces `fg=2`):** Zero-artifact low-framerate compensation: the console repeats each real frame through its flip rate (no GPU work, no 3rd buffer), keeping 120 Hz VRR smooth down to ~22 FPS in unlocked `fps=60` mode.
* **100% native on PS5 (~32 MB RAM):** Runs directly on `libSceAgcDriver` using the game's own motion vectors—no PC, capture card, or 1 GiB memory cuts needed.
* **Recommended FG mode — `40 -> 80 FPS` (120 Hz VRR):** Because 40 FPS base frames have 25% shorter motion vectors (`25.0 ms` vs `33.3 ms`), **`40 -> 80` delivers noticeably cleaner image quality, lower latency, and far less ghosting/texture tearing than `30 -> 60`**. Use `fps=40, res_pct=50, lod_scale=80, refresh_hz=auto, motion_blur=0, low_shadows=1, low_reflections=1, low_volumetric=1, fg=1` (PS5 Fat/Slim) or `fps=40, res_pct=60, refresh_hz=auto, motion_blur=0, fg=1` (PS5 Pro).
* **`30 -> 60 FPS` (for 60 Hz TVs):** Available for 60 Hz displays without 120 Hz/VRR; due to longer 33 ms motion vectors, more edge ghosting or texture tearing can appear during fast camera pans compared to `40 -> 80`. See **[SETTINGS.md](SETTINGS.md)** for full presets.
* **VRR OFF tip & warmup:** Works cleanly in both HDR and SDR. On some 120 Hz monitors/TVs, disabling VRR in PS5 display settings (fixed 120 Hz) noticeably reduces panel overdrive ghosting on `40 -> 80` FG. Allow ~15–20 seconds after loading into gameplay for FG pacing to lock in.
* **Known limitations:**
  * **Frame Generation:** Experimental feature—minor ghosting or occasional unevenness in fast camera motion or when large static HUD overlays (e.g. expanded minimap) are open can still appear. Report bugs via **GitHub Issues** or **Discord** and attach your full log.
  * **Per-frame `.ysc` minigames above 30 FPS:** A few scripted minigames (such as safe cracking or hotwiring) step their dial/timing once per rendered frame instead of using `fwTimer` delta time, making them faster at 40/60 FPS. **Tip:** Tap **`30`** in the Web UI (**Performance -> FPS Cap**) live for the duration of the minigame, then switch right back to `40` or `60` without restarting the game.

## Community & Bug Reports

Have a bug to report, need help with settings, or want to share test results? Join the Discord server: https://discord.gg/Gv3dtgbc8.

## Thermals & Temperatures

Unlocking the 30 FPS cap (especially combined with a lower `res_pct`) removes the idle time between frames, so the PS5 CPU/SoC runs at sustained full load—similar to native 60 FPS titles. Seeing **5–8 °C higher CPU temperatures** compared to stock 30 FPS is expected.

* The PS5's Zen 2 APU is rated up to ~100–105 °C `TjMax` with built-in hardware thermal protection.
* If your console reaches **~88–90 °C** (especially if it already runs at 80–83 °C at stock 30 FPS), check for **dust buildup, restricted airflow, or dry/shifted liquid metal** on older PS5 Fat units.
* **Recommended steps if temps are high:**
  * Adjust your fan curve / target temperature via **etaHEN / PS5 Fan Control**.
  * Ensure open ventilation and clean the heatsink/fan of dust.
  * Optionally raise `res_pct` (e.g. `55`–`60`) or lower `fps` to reduce sustained CPU load.

## Building from Source

### Docker (macOS / Linux / Windows)
```sh
chmod +x build.sh
./build.sh
```
The compiled `.elf` is written to `src/`.

### Local `ps5-payload-sdk`
```sh
export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
cd src
make
```

### GitHub Actions
Every code push automatically runs host unit tests and builds the payload via `.github/workflows/build.yml`; pushes to `main` also publish the `.elf` to **Releases** and update `repo.json`.

## Credits

* **[armanate](https://github.com/armanate/rdr2-60fps-runtime-patcher)** — runtime payload architecture, process/context verification, and DMAP page-table write logic.
* **[OverkillLabs3](https://github.com/OverkillLabs3)** — `pro_highres` PS5 Pro heap expansion, even render-resolution rounding (`compute_resolution`), resolution unit tests ([PR #16](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/16)), and full mapping of all 108 `fwGraphicsSettings` / `fwAdvancedGraphicsSettings` offsets & runtime globals ([Issue #20](https://github.com/HSgod/ps5-fpsunlocker-gta6/issues/20)).
* **[joshdurum](https://github.com/joshdurum)** — 60 Hz FrameGen VSync pacing, self-correcting VBlank phase-nudge, and photometric anti-ghosting guards ([PR #45](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/45), [PR #52](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/52)).
* **[AndrewsK30](https://github.com/AndrewsK30)** — Frame Generation buffer preservation across `sceVideoOutRegisterBuffers2` re-registrations and temporal motion validation anti-ghosting ([PR #55](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/55), [PR #56](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/56)).
* **[S01anum](https://github.com/S01anum)** — flip-rate VRR LFC (`lfc=1`) implementation and scheduler tests ([PR #69](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/69)).
* **[Andrea17982](https://github.com/Andrea17982)** — Anti-Downgrade config persistence, Docker `build.sh` fix, and `.rodata`-based Sky & Side Darkening Fix ([PR #70](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/70), [PR #71](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/71), [PR #74](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/74)).
* **[CaiMiao](https://github.com/CaiMiao)** — moving daemon `PID_PATH` to `/system_tmp` ([PR #63](https://github.com/HSgod/ps5-fpsunlocker-gta6/pull/63)).
* **[TheaCriminal](https://github.com/TheaCriminal)** — additional `fwTimer` / region offsets referenced from the XML patch.
* **[Eizovoid](https://github.com/Eizovoid/gta-vi-ps5-patches)** — root-cause lead for the `CE-108255-1` close-game error (reimplemented here as a full `SPACECHECK00.dat` probe bypass).
* **[illusionyy](https://github.com/illusionyy/ps-patch-system)** — original HDMI 120 Hz output negotiation method (`sceVideoOutIsOutputSupported` / `sceVideoOutConfigureOutput` mode `15`), rewritten here as a fast direct-GOT hook with automatic 60 Hz fallback.
