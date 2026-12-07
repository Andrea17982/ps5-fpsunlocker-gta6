/* vt_bridge.c -- ViceTuner live modules & HTTP Web UI bridge. */
#include "offsets.h"
#include "vt_bridge.h"

#include "vt_antidowngrade.h"
#include "vt_camera.h"
#include "vt_mediatile.h"
#include "vt_timecycle.h"
#include "fg_runtime.h"
#include "fg_sched.h"
#include "lfc_runtime.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define G_DRS_SCALE_RVA      VT_DRS_SCALE_RVA

static struct vt_bridge_io g_io;
static struct vt_state     g_st;
static int                 g_srv_fd = -1;
static unsigned long       g_last_fps_ms = 0;
static unsigned long       g_last_temp_ms = 0;
static unsigned long       g_last_vrr_ms = 0;
static uint64_t            g_last_fc = 0;
static int                 g_low_streak = 0;
static int                 g_high_streak = 0;
static int                 g_drs_low_streak = 0;
static int                 g_drs_high_streak = 0;
static int                 g_pause_120_active = 0;

static unsigned long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long)((uint64_t)t.tv_sec * 1000ull + (uint64_t)t.tv_nsec / 1000000ull);
}

static void push_shm_to_game(struct vt_state *st) {
    if (!st->game_attached || !g_io.write_mem) return;
    g_io.write_mem((uint32_t)st->game_pid,
                   st->game_base + VT_TC_SHM_RVA + 8u,
                   (const uint8_t *)&st->shm.enabled,
                   sizeof(st->shm) - 8u);
}

static void push_camera_to_game(struct vt_state *st) {
    if (!st->game_attached || !g_io.write_mem) return;
    g_io.write_mem((uint32_t)st->game_pid,
                   st->game_base + VT_CAM_SHM_RVA,
                   (const uint8_t *)&st->cam_shm,
                   sizeof(st->cam_shm));
}

static void apply_patch_group(uint32_t pid, uint64_t base,
                              const struct vt_patch_site *sites, size_t n, int enable) {
    size_t i;
    if (!g_io.read_mem || !g_io.write_mem) return;
    for (i = 0; i < n; i++) {
        uint8_t cur[16];
        const uint8_t *want = enable ? sites[i].patched : sites[i].orig;
        const uint8_t *other = enable ? sites[i].orig : sites[i].patched;
        if (sites[i].len > sizeof(cur)) continue;
        if (g_io.read_mem(pid, base + sites[i].rva, cur, sites[i].len)) continue;
        if (memcmp(cur, want, sites[i].len) == 0) continue;
        if (memcmp(cur, other, sites[i].len) != 0) continue;
        g_io.write_mem(pid, base + sites[i].rva, want, sites[i].len);
    }
}

static void apply_antidowngrade_to_game(struct vt_state *st) {
    if (!st->game_attached || !g_io.write_mem) return;
    uint32_t pid = (uint32_t)st->game_pid;
    uint64_t base = st->game_base;
    apply_patch_group(pid, base, VT_SKY_FIX_SITES, VT_SKY_FIX_COUNT, (int)st->sky_fix);
    apply_patch_group(pid, base, VT_LOD_LOCK_SITES, VT_LOD_LOCK_COUNT, (int)st->lod_lock);
    apply_patch_group(pid, base, VT_QUALITY_LOCK_SITES, VT_QUALITY_LOCK_COUNT, (int)st->quality_lock);
}

static int vt_cave_clean_or_ours(uint32_t pid, uint64_t addr,
                                 const uint8_t *want, size_t len) {
    uint8_t cur[256];
    size_t i;
    if (len > sizeof(cur) || !g_io.read_mem || g_io.read_mem(pid, addr, cur, (uint32_t)len))
        return 0;
    if (memcmp(cur, want, len) == 0)
        return 1;
    for (i = 0; i < len; i++) {
        if (cur[i] != 0x00 && cur[i] != 0x90 && cur[i] != 0xcc)
            return 0;
    }
    return 1;
}

static void install_timecycle_hook(struct vt_state *st) {
    uint8_t cur[7];
    uint32_t pid = (uint32_t)st->game_pid;
    uint64_t base = st->game_base;
    if (!g_io.read_mem || !g_io.write_mem) return;
    if (g_io.read_mem(pid, base + VT_TC_HOOK_RVA, cur, 7)) return;
    if (memcmp(cur, VT_TC_HOOK_PATCH, 7) == 0) {
        push_shm_to_game(st);
        return;
    }
    if (memcmp(cur, VT_TC_HOOK_ORIG, 7) != 0) {
        if (g_io.log_fn) g_io.log_fn("WARN", "vt: timecycle hook bytes mismatch");
        return;
    }
    if (!vt_cave_clean_or_ours(pid, base + VT_TC_CAVE_RVA, VT_TC_CAVE_BYTES, sizeof(VT_TC_CAVE_BYTES))) {
        if (g_io.log_fn) g_io.log_fn("WARN", "vt: timecycle cave 0x%x busy (another patch active), skipping", VT_TC_CAVE_RVA);
        return;
    }
    g_io.write_mem(pid, base + VT_TC_SHM_RVA, (const uint8_t *)&st->shm, sizeof(st->shm));
    g_io.write_mem(pid, base + VT_TC_CAVE_RVA, VT_TC_CAVE_BYTES, sizeof(VT_TC_CAVE_BYTES));
    g_io.write_mem(pid, base + VT_TC_HOOK_RVA, VT_TC_HOOK_PATCH, 7);
    if (g_io.log_fn) g_io.log_fn("OK", "vt: timecycle ReShade hook installed (0x%x)", VT_TC_CAVE_RVA);
}

static void install_camera_hooks(struct vt_state *st) {
    uint8_t cur[8];
    uint32_t pid = (uint32_t)st->game_pid;
    uint64_t base = st->game_base;
    if (!g_io.read_mem || !g_io.write_mem) return;
    push_camera_to_game(st);
    if (!g_io.read_mem(pid, base + VT_CAM_FOV_RVA, cur, 8) &&
        memcmp(cur, VT_CAM_FOV_ORIG, 8) == 0) {
        if (vt_cave_clean_or_ours(pid, base + VT_CAM_FOV_CAVE_RVA, VT_CAM_FOV_CAVE, sizeof(VT_CAM_FOV_CAVE))) {
            g_io.write_mem(pid, base + VT_CAM_FOV_CAVE_RVA, VT_CAM_FOV_CAVE, sizeof(VT_CAM_FOV_CAVE));
            g_io.write_mem(pid, base + VT_CAM_FOV_RVA, VT_CAM_FOV_PATCH, 8);
        } else if (g_io.log_fn) {
            g_io.log_fn("WARN", "vt: camera FOV cave 0x%x busy, skipping", VT_CAM_FOV_CAVE_RVA);
        }
    }
    if (!g_io.read_mem(pid, base + VT_CAM_ASP_RVA, cur, 8) &&
        memcmp(cur, VT_CAM_ASP_ORIG, 8) == 0) {
        if (vt_cave_clean_or_ours(pid, base + VT_CAM_ASP_CAVE_RVA, VT_CAM_ASP_CAVE, sizeof(VT_CAM_ASP_CAVE))) {
            g_io.write_mem(pid, base + VT_CAM_ASP_CAVE_RVA, VT_CAM_ASP_CAVE, sizeof(VT_CAM_ASP_CAVE));
            g_io.write_mem(pid, base + VT_CAM_ASP_RVA, VT_CAM_ASP_PATCH, 8);
        } else if (g_io.log_fn) {
            g_io.log_fn("WARN", "vt: camera aspect cave 0x%x busy, skipping", VT_CAM_ASP_CAVE_RVA);
        }
    }
    if (g_io.log_fn) g_io.log_fn("OK", "vt: camera FOV/Aspect hooks installed");
}

static void on_live_update_cb(struct vt_state *st) {
    vt_config_save(&st->cfg, VT_CONFIG_PATH);
    push_shm_to_game(st);
}

static void on_camera_update_cb(struct vt_state *st) {
    push_camera_to_game(st);
}

static void on_lod_lock_update_cb(struct vt_state *st) {
    /* keep the switches in the config file, or they are off again after a restart (#67) */
    st->cfg.lod_lock     = st->lod_lock;
    st->cfg.sky_fix      = st->sky_fix;
    st->cfg.quality_lock = st->quality_lock;
    vt_config_save(&st->cfg, VT_CONFIG_PATH);
    apply_antidowngrade_to_game(st);
}

static void push_fg_ctrl_to_game(struct vt_state *st) {
    struct fg_rt_ctrl ctrl;
    if (!st->game_attached || !g_io.write_mem) return;
    memset(&ctrl, 0, sizeof(ctrl));
    ctrl.fg_paused    = st->cfg.fg  ? 0u : 1u;
    ctrl.atw_disabled = st->cfg.atw ? 0u : 1u;
    g_io.write_mem((uint32_t)st->game_pid,
                   st->game_base + FG_RT_CTRL_RVA,
                   (const uint8_t *)&ctrl, sizeof(ctrl));
}

static void push_drs_scale_to_game(struct vt_state *st, uint32_t pct) {
    if (!st->game_attached || !g_io.write_mem || st->drs_max_pct == 0u) return;
    if (pct > st->drs_max_pct) pct = st->drs_max_pct;
    if (pct < 45u) pct = 45u;
    uint32_t out_w = (st->drs_out_res == 1440u) ? 2560u : (st->drs_out_res == 1080u ? 1920u : 3840u);
    /* Align width to a multiple of 32 so 16:9 height (rw * 9 / 16) is always even */
    uint32_t rw = ((out_w * pct + 50u) / 100u + 16u) & ~31u;
    if (rw < 640u) rw = 640u;
    if (rw > out_w) rw = out_w;
    float scale = ((float)rw + 0.45f) / (float)out_w;
    st->drs_pct = pct;
    g_io.write_mem((uint32_t)st->game_pid, st->game_base + G_DRS_SCALE_RVA,
                   (const uint8_t *)&scale, sizeof(scale));
}

static void on_config_save_cb(struct vt_state *st) {
    vt_config_save(&st->cfg, VT_CONFIG_PATH);
    push_fg_ctrl_to_game(st);
    if (st->cfg.drs == 0u && st->drs_max_pct > 0u && st->drs_pct != st->drs_max_pct) {
        g_drs_low_streak = 0;
        g_drs_high_streak = 0;
        push_drs_scale_to_game(st, st->drs_max_pct);
    }
    if (g_io.log_fn) g_io.log_fn("INFO", "vt: saved config to %s", VT_CONFIG_PATH);
    if (g_io.on_cfg_change) g_io.on_cfg_change(&st->cfg, 1);
}

int vt_bridge_init(const struct vt_bridge_io *io, struct vt_config *out_cfg,
                   char *out_url, size_t url_cap) {
    char ip[64];
    if (io) g_io = *io;
    memset(&g_st, 0, sizeof(g_st));
    g_st.lfc_rate           = -1;
    g_st.vrr_on             = -1;
    g_st.auto_lod           = 1.00f;
    g_st.on_live_update     = on_live_update_cb;
    g_st.on_camera_update   = on_camera_update_cb;
    g_st.on_lod_lock_update = on_lod_lock_update_cb;
    g_st.on_config_save     = on_config_save_cb;

    if (vt_config_load(&g_st.cfg, VT_CONFIG_PATH) != 0) {
        if (vt_config_load(&g_st.cfg, VT_LEGACY_PATH) == 0) {
            if (g_io.log_fn)
                g_io.log_fn("INFO", "vt: migrated legacy settings from %s", VT_LEGACY_PATH);
        }
        vt_config_save(&g_st.cfg, VT_CONFIG_PATH);
    }
    g_st.lod_lock     = g_st.cfg.lod_lock; /* the saved Anti-Downgrade switches (#67) */
    g_st.sky_fix      = g_st.cfg.sky_fix;
    g_st.quality_lock = g_st.cfg.quality_lock;
    vt_sliders_from_preset(&g_st.sliders, g_st.cfg.preset);
    if (g_st.cfg.sliders_custom) {
        g_st.sliders.saturation  = g_st.cfg.sl_saturation;
        g_st.sliders.contrast    = g_st.cfg.sl_contrast;
        g_st.sliders.exposure    = g_st.cfg.sl_exposure;
        g_st.sliders.bloom       = g_st.cfg.sl_bloom;
        g_st.sliders.neon_boost  = g_st.cfg.sl_neon_boost;
        g_st.sliders.black_level = g_st.cfg.sl_black_level;
        g_st.sliders.hdr_white   = g_st.cfg.sl_hdr_white;
        g_st.sliders.color_temp  = g_st.cfg.sl_color_temp;
        g_st.sliders.shadow_dist = g_st.cfg.sl_shadow_dist;
        g_st.sliders.lod_mult    = g_st.cfg.sl_lod_mult;
        vt_sliders_clamp(&g_st.sliders);
    }
    g_st.sliders.no_vignette  = g_st.cfg.no_vignette ? 1u : 0u;
    g_st.sliders.no_grain     = g_st.cfg.no_grain ? 1u : 0u;
    g_st.sliders.no_ca        = g_st.cfg.no_ca ? 1u : 0u;
    g_st.sliders.no_lens_dist = g_st.cfg.no_lens_dist ? 1u : 0u;
    vt_build_shm(&g_st.shm, g_st.cfg.preset, &g_st.sliders, g_st.auto_lod);
    vt_camera_defaults(&g_st.cam);
    vt_camera_build_shm(&g_st.cam_shm, &g_st.cam);

    g_srv_fd = vt_web_start((uint16_t)g_st.cfg.web_port);
    vt_web_get_local_ip(ip, sizeof(ip));
    if (g_srv_fd >= 0) {
        if (out_url && url_cap > 0)
            snprintf(out_url, url_cap, "http://%s:%u", ip, g_st.cfg.web_port);
        if (g_io.log_fn)
            g_io.log_fn("OK", "vt: Web UI listening on http://%s:%u", ip, g_st.cfg.web_port);
    } else {
        if (out_url && url_cap > 0)
            out_url[0] = '\0';
        if (g_io.log_fn)
            g_io.log_fn("WARN", "vt: failed to bind Web UI port %u", g_st.cfg.web_port);
    }

    vt_mediatile_setup((uint16_t)g_st.cfg.web_port, g_io.log_fn);
    g_last_fps_ms = now_ms();
    if (out_cfg) *out_cfg = g_st.cfg;
    return (g_srv_fd >= 0) ? 0 : -1;
}

void vt_bridge_set_sysinfo(int is_pro, uint32_t fw_ver) {
    g_st.is_pro = is_pro ? 1 : 0;
    g_st.fw_ver = fw_ver;
}

void vt_bridge_set_compat(int hz120_active, int fg_cave_conflict, const char *title_id) {
    g_st.hz120_active     = hz120_active ? 1 : 0;
    g_st.fg_cave_conflict = fg_cave_conflict ? 1 : 0;
    if (title_id && title_id[0]) {
        snprintf(g_st.title_id, sizeof(g_st.title_id), "%s", title_id);
    }
}

void vt_bridge_set_drs_bounds(uint32_t boot_res_pct, uint32_t output_res) {
    g_st.drs_max_pct = boot_res_pct;
    g_st.drs_pct     = boot_res_pct;
    g_st.drs_out_res = output_res;
    g_drs_low_streak = 0;
    g_drs_high_streak = 0;
}

void vt_bridge_attach(uint32_t pid, uint64_t base) {
    g_st.game_pid      = (int)pid;
    g_st.game_base     = base;
    g_st.game_attached = 1;
    g_last_fc          = 0;
    g_low_streak       = 0;
    g_high_streak      = 0;
    g_last_fps_ms      = now_ms();
    install_timecycle_hook(&g_st);
    install_camera_hooks(&g_st);
    push_fg_ctrl_to_game(&g_st);
    if (g_st.lod_lock || g_st.sky_fix || g_st.quality_lock)
        apply_antidowngrade_to_game(&g_st);
}

void vt_bridge_detach(void) {
    g_st.game_attached = 0;
    g_st.game_pid      = 0;
    g_st.game_base     = 0;
    g_st.live_fps      = 0.0f;
    g_st.auto_lod      = 1.00f;
    g_st.fg_flips      = 0u;
    g_st.fg_skips      = 0u;
    g_st.fg_avg_dt_us  = 0u;
    g_st.fg_rate       = 0u;
    g_st.fg_reg_state  = 0u;
    g_st.lfc_rate      = -1;
    g_st.lfc_changes   = 0u;
    g_st.hz120_active  = 0;
    g_st.fg_cave_conflict = 0;
    g_st.title_id[0]   = '\0';
    g_last_fc          = 0;
    g_low_streak       = 0;
    g_high_streak      = 0;
    g_pause_120_active = 0;
}

void vt_bridge_poll(int timeout_ms) {
    vt_web_poll(g_srv_fd, &g_st, timeout_ms);
    unsigned long now = now_ms();
    if (g_io.read_temps && (g_last_temp_ms == 0 || now - g_last_temp_ms >= 1000u)) {
        g_last_temp_ms = now;
        g_io.read_temps(&g_st.cpu_temp_c, &g_st.soc_temp_c);
    }
    if (g_io.read_vrr && !g_st.game_attached &&
        (g_last_vrr_ms == 0 || now - g_last_vrr_ms >= 5000u)) {
        g_last_vrr_ms = now;
        g_io.read_vrr(&g_st.vrr_on, &g_st.vrr_min_hz, &g_st.vrr_max_hz);
    }
    if (!g_st.game_attached || !g_io.read_mem) return;

    if (now - g_last_fps_ms < 500u) return;
    unsigned long dt = now - g_last_fps_ms;
    g_last_fps_ms = now;

    uint64_t fc = 0;
    if (g_io.read_mem((uint32_t)g_st.game_pid, g_st.game_base + VT_TC_SHM_RVA,
                      (uint8_t *)&fc, sizeof(fc)) != 0)
        return;

    g_st.shm.frame_count = fc;
    if (g_last_fc == 0 && fc > 0) {
        apply_antidowngrade_to_game(&g_st);
        push_shm_to_game(&g_st);
        push_camera_to_game(&g_st);
    }
    if (g_last_fc > 0 && fc >= g_last_fc && dt > 0) {
        uint64_t dfc = fc - g_last_fc;
        g_st.live_fps = (float)dfc * 1000.0f / (float)dt;
        /* #9: Universal Auto 120 FPS in Pause/Map menu on 120 Hz displays (works in
         * FG, VRR LFC, and plain native modes — PostFX 3D frame counter pauses in
         * Pause/Map and resumes immediately in gameplay). */
        if (g_st.hz120_active && g_st.cfg.fps > 0u && g_st.cfg.fps < 120u &&
            fc > 500ull && g_io.write_mem) {
            if (!g_pause_120_active && dfc <= 2ull) {
                uint32_t ft120 = 8333u;
                uint8_t auto_lock = 0xffu;
                g_pause_120_active = 1;
                g_io.write_mem((uint32_t)g_st.game_pid, g_st.game_base + FG_TARGET_FT_US_RVA,
                               (const uint8_t *)&ft120, 4u);
                g_io.write_mem((uint32_t)g_st.game_pid, g_st.game_base + VT_REQ_FRAMELOCK_RVA,
                               &auto_lock, 1u);
                if (g_st.fg_reg_state != 0u) {
                    struct fg_rt_ctrl ctrl;
                    memset(&ctrl, 0, sizeof(ctrl));
                    ctrl.fg_paused    = 1u;
                    ctrl.atw_disabled = g_st.cfg.atw ? 0u : 1u;
                    g_io.write_mem((uint32_t)g_st.game_pid, g_st.game_base + FG_RT_CTRL_RVA,
                                   (const uint8_t *)&ctrl, sizeof(ctrl));
                }
                if (g_io.log_fn)
                    g_io.log_fn("INFO", "pause120: Pause/Map -> 120 FPS (fc_dt=%llu)",
                                (unsigned long long)dfc);
            } else if (g_pause_120_active && dfc >= 8ull) {
                uint32_t ft_user = 1000000u / g_st.cfg.fps;
                uint8_t auto_lock = 0xffu;
                g_pause_120_active = 0;
                g_io.write_mem((uint32_t)g_st.game_pid, g_st.game_base + FG_TARGET_FT_US_RVA,
                               (const uint8_t *)&ft_user, 4u);
                g_io.write_mem((uint32_t)g_st.game_pid, g_st.game_base + VT_REQ_FRAMELOCK_RVA,
                               &auto_lock, 1u);
                if (g_st.fg_reg_state != 0u)
                    push_fg_ctrl_to_game(&g_st);
                if (g_io.log_fn)
                    g_io.log_fn("INFO", "pause120: Gameplay -> restored %u FPS (fc_dt=%llu)",
                                g_st.cfg.fps, (unsigned long long)dfc);
            }
        }
        if (g_st.cfg.auto_fps == 40u || g_st.cfg.auto_fps == 60u) {
            float target = (float)g_st.cfg.auto_fps;
            if (g_st.live_fps < target - 3.0f) {
                g_high_streak = 0;
                if (++g_low_streak >= 3 && g_st.auto_lod > 0.55f) {
                    g_st.auto_lod -= 0.05f;
                    g_low_streak = 0;
                    vt_build_shm(&g_st.shm, g_st.cfg.preset, &g_st.sliders, g_st.auto_lod);
                    push_shm_to_game(&g_st);
                }
            } else if (g_st.live_fps >= target - 0.5f) {
                g_low_streak = 0;
                if (++g_high_streak >= 8 && g_st.auto_lod < 1.00f) {
                    g_st.auto_lod += 0.05f;
                    if (g_st.auto_lod > 1.00f) g_st.auto_lod = 1.00f;
                    g_high_streak = 0;
                    vt_build_shm(&g_st.shm, g_st.cfg.preset, &g_st.sliders, g_st.auto_lod);
                    push_shm_to_game(&g_st);
                }
            }
        }
        /* Dynamic Resolution Scaling (DRS): smoothly scales down within boot VRAM ceiling */
        if (g_st.cfg.drs > 0u && g_st.drs_max_pct >= 47u) {
            float target = (float)g_st.cfg.drs;
            uint32_t floor_pct = (g_st.drs_max_pct > 60u) ? (g_st.drs_max_pct - 15u) : 45u;
            if (floor_pct < 45u) floor_pct = 45u;
            if (g_st.live_fps < target - 2.5f) {
                g_drs_high_streak = 0;
                if (++g_drs_low_streak >= 2 && g_st.drs_pct > floor_pct) {
                    uint32_t next_pct = (g_st.drs_pct >= floor_pct + 2u) ? (g_st.drs_pct - 2u) : floor_pct;
                    g_drs_low_streak = 0;
                    push_drs_scale_to_game(&g_st, next_pct);
                }
            } else if (g_st.live_fps >= target - 0.5f) {
                g_drs_low_streak = 0;
                if (++g_drs_high_streak >= 6 && g_st.drs_pct < g_st.drs_max_pct) {
                    uint32_t next_pct = (g_st.drs_pct + 2u <= g_st.drs_max_pct) ? (g_st.drs_pct + 2u) : g_st.drs_max_pct;
                    g_drs_high_streak = 0;
                    push_drs_scale_to_game(&g_st, next_pct);
                }
            }
        }
    }
    g_last_fc = fc;

    /* Sample live FrameGen telemetry from FG_RT_CTX_RVA if active */
    {
        struct fg_rt_ctx fctx;
        if (g_io.read_mem((uint32_t)g_st.game_pid, g_st.game_base + FG_RT_CTX_RVA,
                          (uint8_t *)&fctx, sizeof(fctx)) == 0 &&
            fctx.reg_state != 0u) {
            g_st.fg_flips     = fctx.fg_flip_cnt;
            g_st.fg_skips     = fctx.fg_skip_cnt;
            g_st.fg_avg_dt_us = fctx.avg_dt_us;
            g_st.fg_rate      = (uint32_t)fctx.game_flip_rate;
            g_st.fg_reg_state = fctx.reg_state;
            if (g_st.vrr_on < 0 && fctx.fg_buf_va != 0ull) {
                struct fg_pace_ctl sched;
                if (g_io.read_mem((uint32_t)g_st.game_pid,
                                  fctx.fg_buf_va + FG_SCRATCH_OFF + FG_SCHED_OFF,
                                  (uint8_t *)&sched, sizeof(sched)) == 0 &&
                    sched.vrr_probed && sched.vrr_on >= 0) {
                    g_st.vrr_on     = sched.vrr_on;
                    g_st.vrr_min_hz = sched.vrr_min_hz;
                    g_st.vrr_max_hz = sched.vrr_max_hz;
                }
            }
        }
    }

    /* Sample live LFC telemetry from LFC_RT_CTX_RVA if active */
    {
        struct lfc_rt_ctx lctx;
        g_st.lfc_rate = -1;
        if (g_io.read_mem((uint32_t)g_st.game_pid, g_st.game_base + LFC_RT_CTX_RVA,
                          (uint8_t *)&lctx, sizeof(lctx)) == 0 &&
            lctx.flips != 0u && !lctx.off) {
            g_st.lfc_rate    = lctx.held_rate >= 0 ? lctx.held_rate : lctx.game_flip_rate;
            g_st.lfc_changes = lctx.rate_changes;
        }
    }
}

void vt_bridge_shutdown(void) {
    vt_web_stop(g_srv_fd);
    g_srv_fd = -1;
}

void vt_bridge_reload_config(void) {
    vt_config_load(&g_st.cfg, VT_CONFIG_PATH);
    g_st.lod_lock     = g_st.cfg.lod_lock;
    g_st.sky_fix      = g_st.cfg.sky_fix;
    g_st.quality_lock = g_st.cfg.quality_lock;
    vt_sliders_from_preset(&g_st.sliders, g_st.cfg.preset);
    if (g_st.cfg.sliders_custom) {
        g_st.sliders.saturation  = g_st.cfg.sl_saturation;
        g_st.sliders.contrast    = g_st.cfg.sl_contrast;
        g_st.sliders.exposure    = g_st.cfg.sl_exposure;
        g_st.sliders.bloom       = g_st.cfg.sl_bloom;
        g_st.sliders.neon_boost  = g_st.cfg.sl_neon_boost;
        g_st.sliders.black_level = g_st.cfg.sl_black_level;
        g_st.sliders.hdr_white   = g_st.cfg.sl_hdr_white;
        g_st.sliders.color_temp  = g_st.cfg.sl_color_temp;
        g_st.sliders.shadow_dist = g_st.cfg.sl_shadow_dist;
        g_st.sliders.lod_mult    = g_st.cfg.sl_lod_mult;
        vt_sliders_clamp(&g_st.sliders);
    }
    g_st.sliders.no_vignette  = g_st.cfg.no_vignette ? 1u : 0u;
    g_st.sliders.no_grain     = g_st.cfg.no_grain ? 1u : 0u;
    g_st.sliders.no_ca        = g_st.cfg.no_ca ? 1u : 0u;
    g_st.sliders.no_lens_dist = g_st.cfg.no_lens_dist ? 1u : 0u;
    vt_build_shm(&g_st.shm, g_st.cfg.preset, &g_st.sliders, g_st.auto_lod);
}

const struct vt_config *vt_bridge_config(void) {
    return &g_st.cfg;
}
