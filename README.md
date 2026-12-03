# GTA VI FPS Unlocker (PS5)

A lightweight `.elf` runtime payload for jailbroken **PlayStation 5** & **PS5 Pro** consoles that unlocks the 30 FPS cap, fixes delta-time game speed above 30 FPS, and lets you customize the internal render resolution scale (`TAA2U` on base PS5, **PSSR** on PS5 Pro) in *Grand Theft Auto VI* directly in memory—without modifying any game files on disk or degrading graphics quality presets.

## Requirements

* Jailbroken PlayStation 5 or PS5 Pro
* **Grand Theft Auto VI (`PPSA01547`, `PPSA29660`, `PPSA38500` — `v01.002.001`)**

## Download

* **Direct download:** Grab the latest prebuilt `.elf` from **Releases** (`https://github.com/HSgod/ps5-fpsunlocker-gta6/releases/latest`).
* **PS5 Payload Manager (auto-updates):**
  1. Open **PS5 Payload Manager** -> **Settings** -> enable **Multiple Payload Sources**.
  2. Go to **Manage Sources** -> **+ Add Source**.
  3. Paste:
     ```
     https://raw.githubusercontent.com/HSgod/ps5-fpsunlocker-gta6/main/repo.json
     ```

## Usage

1. Load the `GTAVI UnlockFPS` `.elf` payload through your Payload Manager (PLDMGR / `elfldr`).
2. A PS5 notification will appear confirming the payload is ready and waiting for GTAVI (`PPSA01547` / `PPSA29660` / `PPSA38500`) to launch *(up to 10 minutes in one-shot mode, or indefinitely when `daemon=1`)*.
3. Start GTAVI *(load the payload **before** starting the game so built-in 120 Hz negotiation, `TAA2U` / `PSSR` scaling, Frame Generation, and optional graphics tweaks apply before init)*.
4. Once detected, the payload verifies the target code in memory, applies the patches, confirms readback, and either exits (`daemon=0`) or stays running in the background to re-patch future launches (`daemon=1`). Running the payload again automatically replaces any existing daemon instance and reloads `fps.txt`.

## Configuration & Presets

On first run, the payload creates `/data/gtavi-unlockfps/fps.txt` with default settings (**`fps=60`**, **`res_pct=50`** (`1920x1080` internal), **`refresh_hz=auto`**, **`close_fix=1`**). Edit it anytime over FTP without rebuilding.

* **[SETUP.md](SETUP.md)** — full list of all `fps.txt` options, `res_pct` resolution reference table, and memory limit guide.
* **[SETTINGS.md](SETTINGS.md)** — ready-to-use presets for **PS5 Fat/Slim** & **PS5 Pro** and how to combine `output_res` with `res_pct`.

Logs are saved to `/data/gtavi-unlockfps/gtavi-unlockfps.log`.

## Frame Generation (Experimental)
Set `fg=1` in your config to double your target framerate natively on the PS5 GPU (**30 -> 60 FPS** or **40 -> 80 FPS**).

* **Zero input lag:** Unlike traditional Frame Generation (like Lossless Scaling) that holds back a real frame to blend between two frames, this predicts the next frame forward—so real frames reach the screen immediately with no extra delay.
* **100% native on PS5:** Runs directly on the PS5 GPU using the game's own motion data (no PC, capture card, or external apps needed).
* **Recommended presets:** `fps=30, res_pct=55, refresh_hz=auto, motion_blur=0, low_shadows=1, low_reflections=1, low_volumetric=1, fg=1` (PS5 Fat/Slim) or `fps=30, res_pct=60, refresh_hz=auto, motion_blur=0, fg=1` (PS5 Pro). See **[SETTINGS.md](SETTINGS.md)** for full presets.
* **Current status (v1.31):** Stable on 60 Hz, 120 Hz, and VRR displays (`4K` / `1440p` / `1080p`) with minimal ghosting and locked HUD zones. **What's still in progress:** dialing in full native-like smoothness during fast camera pans without reintroducing ghosting or texture artifacts—that's our main focus for upcoming updates.
* **Known limitations:** Experimental feature—minor ghosting or occasional unevenness in fast camera motion can still appear. Report bugs via **GitHub Issues** or **Discord** and attach your full log.

## Community & Bug Reports

Have a bug to report, need help with settings, or want to share test results? Join the Discord server: https://discord.gg/Gv3dtgbc8.

## Thermals & Temperatures

Unlocking the 30 FPS cap (especially combined with a lower `res_pct`) removes the idle time between frames, so the PS5 CPU/SoC runs at sustained full load—similar to native 60 FPS titles. Seeing **5–8 °C higher CPU temperatures** compared to stock 30 FPS is expected.

* The PS5's Zen 2 APU is rated up to ~100–105 °C `TjMax` with built-in hardware thermal protection.
* If your console reaches **~88–90 °C** (especially if it already runs at 80–83 °C at stock 30 FPS), check for **dust buildup, restricted airflow, or dry/shifted liquid metal** on older PS5 Fat units.
* **Recommended steps if temps are high:**
  * Adjust your fan curve / target temperature via **etaHEN / PS5 Fan Control**.
  * Ensure open ventilation and clean the heatsink/fan of dust.
  * Optionally raise `res_pct` (e.g. `55`–`60`) or lower `fps` in `fps.txt` to reduce sustained CPU load.

## How It Works

* Watches running `eboot.bin` processes strictly for `PPSA01547`, `PPSA29660`, and `PPSA38500` without touching memory of system apps or other titles.
* Resolves the game's ASLR base address and verifies **64 bytes of surrounding context** at every patch site before writing (see `src/gtavi-unlockfps.c` for exact RVAs).
* **FPS Unlock & Delta-Time Speed Fix:** Patches both target FPS writer sites and lowers `fwTimer`'s minimum delta-time floor from `1/30s` to `1/3000s` (`0x39aec33e`) so gameplay runs at exact 1.0x speed above 30 FPS.
* **TAA2U & PSSR Render Resolution Scale:** Patches `TAA2U::Update()` (base PS5) and `PSSR::GetRenderDimensions()` (PS5 Pro) with multiple-of-4 width/height rounding so both full-res and half-res buffers are always even.
* **Close-Game `CE-108255-1` Fix (`close_fix=1`):** Bypasses the synchronous `SAVEDATAA00` / `SPACECHECK00.dat` probe (`0x65742c0`) so closing GTAVI no longer triggers `CE-108255-1`.
* **Dynamic Weather Fix (`weather_fix=1`, experimental):** Bypasses the broken `01.002.001` calendar forecast (`0x53bb0f0`) so `CWeather` falls back to the native Leonida regional dynamic weather cycle (rain, clouds, storms) instead of staying stuck on sunny.
* **Built-in HDMI 120 Hz & Automatic Refresh Rate (`refresh_hz=auto`):** Waits for `libSceVideoOut.sprx` initialization and hooks `sceVideoOutOpen` via its GOT slot (`0xa3eaa00`) using a lightweight 111-byte wrapper (`sceVideoOutIsOutputSupported` / `sceVideoOutConfigureOutput` mode `15`) placed in a dynamically verified `.text` tail cave—no external `ps-patch-system` needed. Applies the 120 Hz `sceVideoOutSetFlipRate` dividers only if 120 Hz succeeds, and automatically falls back to 60 Hz on 60 Hz TVs.
* **Early Boot Freeze & Optional Tweaks:** Uses `SIGSTOP`/`SIGCONT` before engine init when boot-time options are enabled (`refresh_hz=auto`/`120`, `pro_highres`, `base_highres`, `output_res`, `pro_rt_half`, `pro_taa2u`, `low_shadows`, `low_reflections`, `low_volumetric`, `lod_scale`, `low_bvh`, `motion_blur`, `fg`).
* Uses kernel DMAP page-table writes on FW >= 8.40, or `mdbg_copyin` on older firmwares.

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
* **Criminai** — additional `fwTimer` / region offsets referenced from the XML patch.
* **[Eizovoid](https://github.com/Eizovoid/gta-vi-ps5-patches)** — root-cause lead for the `CE-108255-1` close-game error (reimplemented here as a full `SPACECHECK00.dat` probe bypass).
* **[illusionyy](https://github.com/illusionyy/ps-patch-system)** — original HDMI 120 Hz output negotiation method (`sceVideoOutIsOutputSupported` / `sceVideoOutConfigureOutput` mode `15`), rewritten here as a fast direct-GOT hook with automatic 60 Hz fallback.
