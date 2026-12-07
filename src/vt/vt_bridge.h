/* vt_bridge.h -- Integrates ViceTuner Web UI, Timecycle ReShade, Camera FOV/21:9,
 * Anti-Downgrade, Live Weather & Media Tile with the core UnlockFPS/FrameGen engine. */
#ifndef VT_BRIDGE_H
#define VT_BRIDGE_H

#include "vt_config.h"
#include "vt_web.h"

#include <stdint.h>

typedef int  (*vt_mem_read_fn)(uint32_t pid, uint64_t addr, uint8_t *out, uint32_t len);
typedef int  (*vt_mem_write_fn)(uint32_t pid, uint64_t addr, const uint8_t *data, uint32_t len);
typedef void (*vt_log_fn)(const char *lvl, const char *fmt, ...);
typedef void (*vt_cfg_apply_fn)(const struct vt_config *cfg, int live_only);
typedef void (*vt_temp_read_fn)(int *cpu_c, int *soc_c);
typedef void (*vt_vrr_read_fn)(int *vrr_on, uint16_t *min_hz, uint16_t *max_hz);

struct vt_bridge_io {
    vt_mem_read_fn  read_mem;
    vt_mem_write_fn write_mem;
    vt_log_fn       log_fn;
    vt_cfg_apply_fn on_cfg_change;
    vt_temp_read_fn read_temps;
    vt_vrr_read_fn  read_vrr;
};

int  vt_bridge_init(const struct vt_bridge_io *io, struct vt_config *out_cfg,
                    char *out_url, size_t url_cap);
void vt_bridge_set_sysinfo(int is_pro, uint32_t fw_ver);
void vt_bridge_set_compat(int hz120_active, int fg_cave_conflict, const char *title_id);
void vt_bridge_set_drs_bounds(uint32_t boot_res_pct, uint32_t output_res);
void vt_bridge_attach(uint32_t pid, uint64_t base);
void vt_bridge_detach(void);
void vt_bridge_poll(int timeout_ms);
void vt_bridge_shutdown(void);
void vt_bridge_reload_config(void);
const struct vt_config *vt_bridge_config(void);

#endif /* VT_BRIDGE_H */
