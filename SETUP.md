# ViceTuner Configuration Guide (`config.txt`)

On first run, ViceTuner creates `/data/vicetuner/config.txt` with default settings *(existing `/data/gtavi-unlockfps/fps.txt` configs and legacy `fg_probe=` keys are migrated automatically)*. You can edit settings live via the **Web UI (`http://<PS5-IP>:6160`)** or over FTP without rebuilding; out-of-range values are clamped to safe defaults.

> **Not sure what to pick?** Use the **one-click presets** in the Web UI (**Performance** tab) or see **[SETTINGS.md](SETTINGS.md)** for ready-to-use **PS5 Fat/Slim** & **PS5 Pro** presets.

## Default `config.txt`

```ini
fps=60
res_pct=50
refresh_hz=auto
output_res=0
motion_blur=1
pro_highres=0
pro_rt_half=0
pro_taa2u=0
low_shadows=0
low_reflections=0
low_volumetric=0
lod_scale=0
low_bvh=0
base_highres=0
close_fix=1
weather_fix=0
fg=0
lfc=0
preset=0
drs=0
lod_lock=0
sky_fix=0
quality_lock=0
no_vignette=0
no_grain=0
no_ca=0
```

---

## 1. Framerate, Display & Frame Generation

| Option | Values | Default | What it does |
| --- | --- | --- | --- |
| **`fps`** | `30` / `40` / `60` | `60` | Target framerate cap (`[LIVE]` in Web UI). On a **60 Hz** TV: `30` locks to 30 FPS (or `30 -> 60` with `fg=1`), `60` unlocks up to 60 FPS. On a **120 Hz** TV (`refresh_hz=auto`/`120`), `40` locks to an even 40.00 FPS (`120 / 3`). |
| **`res_pct`** | `0`, or `25`–`100` | `50` | Internal rendering resolution (% of output). `50` = 1080p at 4K output (default), `0` = game stock. |
| **`refresh_hz`** | `auto` / `60` / `120` | `auto` | Built-in HDMI 120 Hz negotiation (no `ps-patch-system` needed). **`auto`** and **`120`** enable 120 Hz when supported and fall back to 60 Hz on 60 Hz TVs (load payload **before** launching GTAVI); **`60`** keeps stock 60 Hz. |
| **`output_res`** | `0` / `1440` / `1080` | `0` | *(Experimental)* Changes output resolution (`0` = 4K, `1440` = 1440p, `1080` = 1080p) instead of upscaling to 4K. |
| **`motion_blur`** | `0` / `1` | `1` | `[LIVE]` `1` = stock; `0` = disables motion blur for sharper motion (recommended with `fg=1` or `res_pct=50`). |
| **`fg`** | `0` / `1` | `0` | *(Experimental)* `1` = native PS5 GPU **Frame Generation** (~32 MB RAM, auto HDR & SDR): use **`fps=40` (`40 -> 80`) on 120 Hz** for cleanest quality and lowest lag (disabling VRR on some 120 Hz displays further reduces panel overdrive ghosting), or **`fps=30` (`30 -> 60`) on 60 Hz TVs** (more edge artifacts during fast pans than `40 -> 80`). Allow ~15–20s after entering gameplay for pacing to lock in. Must be `1` at boot to register the 3rd buffer; once active, switchable live (`OFF / FrameGen`) in Web UI. |
| **`lfc`** | `0` / `1` | `0` | `[LIVE]` **VRR LFC** for 120 Hz VRR displays (`refresh_hz=auto` / `120`): when the frame rate drops below what the `fps` cap can show without judder (~34 FPS with `fps=60`), the console repeats each real frame more often (flip rate), so new frames still appear the moment they are finished: smooth down to ~22 FPS, zero artifacts, no GPU cost or extra RAM. Inactive while FrameGen (`fg=1`) is running. (`fg=2` from a v2.0.0 config is read as `lfc=1`.) |

### `res_pct` Reference Values (4K Output)

> **Memory limit:** With default settings, going above **`67%`** on base PS5 or **`66%`** on PS5 Pro crashes on startup due to the game's built-in memory limit. To go higher, enable **`pro_highres=1`** (PS5 Pro, 4K output) or **`base_highres=1`** *(experimental, base PS5)* and load the payload **before** starting GTAVI.

| `res_pct` | Internal Res (at 4K `output_res=0`) | Notes |
| --- | --- | --- |
| `70`–`100` | `2688x1512` – `3840x2160` | Requires **`pro_highres=1`** on PS5 Pro (4K output). Tested clean up to `90%` and native 4K. |
| `67` | `2560x1440` | **Stock PS5 Fat/Slim** (`TAA2U`). Crashes on **PS5 Pro** without `pro_highres=1` (use `0` for stock PS5 Pro `2560x1440`). |
| `55`–`60` | `2112x1188` – `2304x1296` | Sharper image (`66%` is the upper limit on **PS5 Pro** without `pro_highres`). |
| **`50`** | **`1920x1080`** | **Default** — ~44% fewer pixels than base PS5 stock, keeps graphics settings stock. |

---

## 2. PS5 Pro Options

| Option | Values | Default | What it does |
| --- | --- | --- | --- |
| **`pro_highres`** | `0` / `1` | `0` | *(PS5 Pro, 4K output)* Expands PS5 Pro video memory at startup so `res_pct` above `66` (up to `90` / native 4K) runs with full RT without crashing. |
| **`pro_rt_half`** | `0` / `1` | `0` | *(Experimental, PS5 Pro)* Lowers PS5 Pro's RT / GI quality tier to base PS5 level across all 4 readers for higher FPS while keeping PSSR and normal ocean water. |
| **`pro_taa2u`** | `0` / `1` | `0` | *(Experimental, PS5 Pro)* Uses standard TAA2U instead of PSSR on PS5 Pro (can improve GPU FPS or reduce foliage shimmering). |

---

## 3. Performance & Graphics Tweaks *(Experimental)*

All options below default to **`0`** and require loading the payload **before** starting GTAVI:

| Option | Values | Default | What it does |
| --- | --- | --- | --- |
| **`low_shadows`** | `0`–`3` | `0` | `1` = directional shadow map `1280`; `2` = + fast soft-shadow filter (`12` -> `2`); `3` = + disables dynamic & LOD RT shadows (keeps ocean water & GI intact). |
| **`low_reflections`** | `0` / `1` | `0` | Lowers environment reflection map resolution from `256` to `128` (4x fewer pixels). |
| **`low_volumetric`** | `0` / `1` | `0` | Lowers volumetric clouds and fog quality (raymarch + lighting) for extra GPU FPS. |
| **`lod_scale`** | `0`, or `50`–`100` | `0` | Draw distance % (`0` = stock `100%`). Cuts **CPU and GPU** load in dense city scenes. |
| **`low_bvh`** | `0` / `1` | `0` | Lowers RT BVH geometry tree quality to cut **CPU and GPU** RT overhead. |
| **`base_highres`** | `0` / `1` | `0` | *(Base PS5)* Expands base PS5 video memory at startup for higher `res_pct` (e.g. `output_res=1440` + `res_pct=75-80`; `75` is sweet spot, `80` dips below 30 FPS, `90-100` crashes). |

---

## 4. Stability, Weather & Web UI

| Option | Values | Default | What it does |
| --- | --- | --- | --- |
| **`close_fix`** | `0` / `1` | `1` | Prevents **`CE-108255-1`** when closing the game (`1` = enabled by default). |
| **`weather_fix`** | `0`–`5` | `0` | `[LIVE]` Chapter-aware **Dynamic Weather** controller: `1` = `Auto (Chapter)`, `2` = `Foggy Cycle`, `3` = `Rainy Cycle`, `4` = `Sunny Cycle`, `5` = `Stormy Cycle`. Switches the active seasonal weather cycle, so weather changes **gradually over a few minutes** rather than instantaneously. |
| **`preset`** | `0`–`15` | `0` | Startup Timecycle ReShade preset (`0` = Stock, `1`–`15` = ViceTuner visual profiles). |
| **`drs`** | `0` / `30` / `40` / `60` | `0` | `[LIVE]` Dynamic Resolution Scaling (`TAA2U` & `PSSR`) — smoothly lowers internal render `%` within the boot VRAM ceiling (down to `45%`) to hold the target FPS; requires `res_pct > 0`. |
| **`lod_lock`** | `0` / `1` | `0` | `[LIVE]` Anti-Downgrade: prevents dynamic LOD distance drops during fast movement. |
| **`sky_fix`** | `0` / `1` | `0` | `[LIVE]` Anti-Downgrade: prevents sky/cloud quality downgrades in heavy scenes. |
| **`quality_lock`** | `0` / `1` | `0` | `[LIVE]` Anti-Downgrade: locks Action-Mode quality budget so the engine doesn't scale down effects. |
| **`no_vignette`** | `0` / `1` | `0` | `[LIVE]` ReShade PostFX: disables dark vignette around screen edges. |
| **`no_grain`** | `0` / `1` | `0` | `[LIVE]` ReShade PostFX: disables film grain noise. |
| **`no_ca`** | `0` / `1` | `0` | `[LIVE]` ReShade PostFX: disables chromatic aberration RGB edge fringing. |
| **`web_port`** | `1024`–`65535` | `6160` | TCP port for the built-in ViceTuner Web UI (`http://<PS5-IP>:<web_port>`). |

---

Logs are saved to `/data/vicetuner/vicetuner.log`. See **[SETTINGS.md](SETTINGS.md)** for ready-to-use presets.
