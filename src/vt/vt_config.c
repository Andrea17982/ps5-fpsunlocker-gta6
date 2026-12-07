/* vt_config.c -- ViceTuner persistent configuration loader/saver & JSON. */
#include "vt_config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

void vt_config_defaults(struct vt_config *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->fps             = 60u;
    cfg->res_pct         = 50u;
    cfg->refresh_hz      = 0u; /* auto */
    cfg->output_res      = 0u;
    cfg->pro_highres     = 0u;
    cfg->base_highres    = 0u;
    cfg->pro_rt_half     = 0u;
    cfg->pro_taa2u       = 0u;
    cfg->low_shadows     = 0u;
    cfg->low_reflections = 0u;
    cfg->low_volumetric  = 0u;
    cfg->lod_scale       = 0u;
    cfg->low_bvh         = 0u;
    cfg->motion_blur     = 1u;
    cfg->close_fix       = 1u;
    cfg->weather_fix     = 0u;
    cfg->fg              = 0u;
    cfg->atw             = 1u;
    cfg->lfc             = 0u;
    cfg->web_port        = VT_DEFAULT_PORT;
    cfg->preset          = 0u;
    cfg->auto_fps        = 0u;
    cfg->drs             = 0u;
    cfg->lod_lock        = 0u;
    cfg->sky_fix         = 0u;
    cfg->quality_lock    = 0u;
    cfg->no_vignette     = 0u;
    cfg->no_grain        = 0u;
    cfg->no_ca           = 0u;
    cfg->no_lens_dist    = 0u;
    cfg->sliders_custom  = 0u;
    cfg->sl_saturation   = 1.00f;
    cfg->sl_contrast     = 1.00f;
    cfg->sl_exposure     = 0.00f;
    cfg->sl_bloom        = 1.00f;
    cfg->sl_neon_boost   = 1.00f;
    cfg->sl_black_level  = 1.00f;
    cfg->sl_hdr_white    = 1.00f;
    cfg->sl_color_temp   = 0.00f;
    cfg->sl_shadow_dist  = 1.00f;
    cfg->sl_lod_mult     = 1.00f;
}

void vt_config_clamp(struct vt_config *cfg) {
    if (cfg->fps < 30u) cfg->fps = 30u;
    if (cfg->fps > 120u) cfg->fps = 120u;

    if (cfg->res_pct != 0u) {
        if (cfg->res_pct < 25u) cfg->res_pct = 25u;
        if (cfg->res_pct > 100u) cfg->res_pct = 100u;
    }

    if (cfg->refresh_hz != 0u)
        cfg->refresh_hz = (cfg->refresh_hz >= 100u) ? 120u : 60u;

    if (cfg->output_res != 0u && cfg->output_res != 1080u && cfg->output_res != 1440u)
        cfg->output_res = 0u;

    cfg->pro_highres     = cfg->pro_highres ? 1u : 0u;
    cfg->base_highres    = cfg->base_highres ? 1u : 0u;
    cfg->pro_rt_half     = cfg->pro_rt_half ? 1u : 0u;
    cfg->pro_taa2u       = cfg->pro_taa2u ? 1u : 0u;
    if (cfg->low_shadows > 3u) cfg->low_shadows = 3u;
    cfg->low_reflections = cfg->low_reflections ? 1u : 0u;
    cfg->low_volumetric  = cfg->low_volumetric ? 1u : 0u;

    if (cfg->lod_scale != 0u) {
        if (cfg->lod_scale < 25u) cfg->lod_scale = 25u;
        if (cfg->lod_scale > 150u) cfg->lod_scale = 150u;
    }

    cfg->low_bvh     = cfg->low_bvh ? 1u : 0u;
    cfg->motion_blur = cfg->motion_blur ? 1u : 0u;
    cfg->close_fix   = cfg->close_fix ? 1u : 0u;
    if (cfg->weather_fix > 5u) cfg->weather_fix = 1u;
    if (cfg->fg > 1u) { /* fg=2 was VRR LFC in v2.0.0: that is lfc=1 now */
        cfg->fg  = 0u;
        cfg->lfc = 1u;
    }
    cfg->atw = cfg->atw ? 1u : 0u;
    cfg->lfc = cfg->lfc ? 1u : 0u;

    if (cfg->web_port < 1024u || cfg->web_port > 65535u)
        cfg->web_port = VT_DEFAULT_PORT;

    if (cfg->preset >= 16u) cfg->preset = 0u;
    if (cfg->auto_fps != 0u && cfg->auto_fps != 40u && cfg->auto_fps != 60u)
        cfg->auto_fps = 0u;
    if (cfg->drs != 0u && cfg->drs != 30u && cfg->drs != 40u && cfg->drs != 60u)
        cfg->drs = 0u;
    cfg->lod_lock     = cfg->lod_lock ? 1u : 0u;
    cfg->sky_fix      = cfg->sky_fix ? 1u : 0u;
    cfg->quality_lock = cfg->quality_lock ? 1u : 0u;
    cfg->no_vignette    = cfg->no_vignette ? 1u : 0u;
    cfg->no_grain       = cfg->no_grain ? 1u : 0u;
    cfg->no_ca          = cfg->no_ca ? 1u : 0u;
    cfg->no_lens_dist   = cfg->no_lens_dist ? 1u : 0u;
    cfg->sliders_custom = cfg->sliders_custom ? 1u : 0u;
}

static char *trim_ws(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

int vt_config_set_kv(struct vt_config *cfg, const char *key, const char *val) {
    if (!cfg || !key || !val) return -1;
    unsigned long v = strtoul(val, NULL, 10);

    if      (strcmp(key, "fps") == 0)             cfg->fps = (uint32_t)v;
    else if (strcmp(key, "res_pct") == 0)         cfg->res_pct = (uint32_t)v;
    else if (strcmp(key, "refresh_hz") == 0) {
        if (val[0] == 'a' || val[0] == 'A') cfg->refresh_hz = 0u;
        else cfg->refresh_hz = (uint32_t)v;
    }
    else if (strcmp(key, "output_res") == 0)      cfg->output_res = (uint32_t)v;
    else if (strcmp(key, "pro_highres") == 0)     cfg->pro_highres = (uint32_t)v;
    else if (strcmp(key, "base_highres") == 0)    cfg->base_highres = (uint32_t)v;
    else if (strcmp(key, "pro_rt_half") == 0)     cfg->pro_rt_half = (uint32_t)v;
    else if (strcmp(key, "pro_taa2u") == 0)       cfg->pro_taa2u = (uint32_t)v;
    else if (strcmp(key, "low_shadows") == 0)     cfg->low_shadows = (uint32_t)v;
    else if (strcmp(key, "low_reflections") == 0) cfg->low_reflections = (uint32_t)v;
    else if (strcmp(key, "low_volumetric") == 0)  cfg->low_volumetric = (uint32_t)v;
    else if (strcmp(key, "lod_scale") == 0)       cfg->lod_scale = (uint32_t)v;
    else if (strcmp(key, "low_bvh") == 0)         cfg->low_bvh = (uint32_t)v;
    else if (strcmp(key, "motion_blur") == 0)     cfg->motion_blur = (uint32_t)v;
    else if (strcmp(key, "close_fix") == 0)       cfg->close_fix = (uint32_t)v;
    else if (strcmp(key, "weather_fix") == 0)     cfg->weather_fix = (uint32_t)v;
    else if (strcmp(key, "fg") == 0 || strcmp(key, "fg_probe") == 0) cfg->fg = (uint32_t)v;
    else if (strcmp(key, "atw") == 0)             cfg->atw = (uint32_t)v;
    else if (strcmp(key, "lfc") == 0)             cfg->lfc = (uint32_t)v;
    else if (strcmp(key, "fg_mode") == 0)         { /* legacy key */ }
    else if (strcmp(key, "daemon") == 0)          { /* legacy key, always resident */ }
    else if (strcmp(key, "web_port") == 0)        cfg->web_port = (uint32_t)v;
    else if (strcmp(key, "preset") == 0)          cfg->preset = (uint32_t)v;
    else if (strcmp(key, "auto_fps") == 0)        cfg->auto_fps = (uint32_t)v;
    else if (strcmp(key, "drs") == 0)             cfg->drs = (uint32_t)v;
    else if (strcmp(key, "lod_lock") == 0)        cfg->lod_lock = (uint32_t)v;
    else if (strcmp(key, "sky_fix") == 0)         cfg->sky_fix = (uint32_t)v;
    else if (strcmp(key, "quality_lock") == 0)    cfg->quality_lock = (uint32_t)v;
    else if (strcmp(key, "no_vignette") == 0)     cfg->no_vignette = (uint32_t)v;
    else if (strcmp(key, "no_grain") == 0)        cfg->no_grain = (uint32_t)v;
    else if (strcmp(key, "no_ca") == 0)           cfg->no_ca = (uint32_t)v;
    else if (strcmp(key, "no_lens_dist") == 0)    cfg->no_lens_dist = (uint32_t)v;
    else if (strcmp(key, "sliders_custom") == 0)  cfg->sliders_custom = (uint32_t)v ? 1u : 0u;
    else if (strcmp(key, "sl_saturation") == 0)   { cfg->sl_saturation  = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_contrast") == 0)     { cfg->sl_contrast    = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_exposure") == 0)     { cfg->sl_exposure    = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_bloom") == 0)        { cfg->sl_bloom       = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_neon_boost") == 0)   { cfg->sl_neon_boost  = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_black_level") == 0)  { cfg->sl_black_level = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_hdr_white") == 0)    { cfg->sl_hdr_white   = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_color_temp") == 0)   { cfg->sl_color_temp  = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_shadow_dist") == 0)  { cfg->sl_shadow_dist = (float)atof(val); cfg->sliders_custom = 1u; }
    else if (strcmp(key, "sl_lod_mult") == 0)     { cfg->sl_lod_mult    = (float)atof(val); cfg->sliders_custom = 1u; }
    else return -1;

    vt_config_clamp(cfg);
    return 0;
}

int vt_config_load(struct vt_config *cfg, const char *path) {
    vt_config_defaults(cfg);
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char *hash = strchr(line, '#');
        if (hash) *hash = '\0';
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = trim_ws(line);
        char *v = trim_ws(eq + 1);
        if (*k && *v) vt_config_set_kv(cfg, k, v);
    }
    fclose(f);
    vt_config_clamp(cfg);
    return 0;
}

int vt_config_save(const struct vt_config *cfg, const char *path) {
    mkdir(VT_DATA_DIR, 0777);
    FILE *f = fopen(path, "w");
    if (!f) return -1;

    const char *hz_s = (cfg->refresh_hz == 0u) ? "auto" :
                       (cfg->refresh_hz == 120u ? "120" : "60");
    fprintf(f,
        "fps=%u\n"
        "res_pct=%u\n"
        "refresh_hz=%s\n"
        "output_res=%u\n"
        "motion_blur=%u\n"
        "pro_highres=%u\n"
        "pro_rt_half=%u\n"
        "pro_taa2u=%u\n"
        "low_shadows=%u\n"
        "low_reflections=%u\n"
        "low_volumetric=%u\n"
        "lod_scale=%u\n"
        "low_bvh=%u\n"
        "base_highres=%u\n"
        "close_fix=%u\n"
        "weather_fix=%u\n"
        "fg=%u\n"
        "atw=%u\n"
        "lfc=%u\n"
        "web_port=%u\n"
        "preset=%u\n"
        "auto_fps=%u\n"
        "drs=%u\n"
        "lod_lock=%u\n"
        "sky_fix=%u\n"
        "quality_lock=%u\n"
        "no_vignette=%u\n"
        "no_grain=%u\n"
        "no_ca=%u\n"
        "no_lens_dist=%u\n",
        cfg->fps, cfg->res_pct, hz_s, cfg->output_res,
        cfg->motion_blur, cfg->pro_highres, cfg->pro_rt_half, cfg->pro_taa2u,
        cfg->low_shadows, cfg->low_reflections, cfg->low_volumetric,
        cfg->lod_scale, cfg->low_bvh, cfg->base_highres,
        cfg->close_fix, cfg->weather_fix, cfg->fg, cfg->atw, cfg->lfc,
        cfg->web_port, cfg->preset, cfg->auto_fps, cfg->drs,
        cfg->lod_lock, cfg->sky_fix, cfg->quality_lock,
        cfg->no_vignette, cfg->no_grain, cfg->no_ca, cfg->no_lens_dist);
    if (cfg->sliders_custom) {
        fprintf(f,
            "sl_saturation=%.2f\n"
            "sl_contrast=%.2f\n"
            "sl_exposure=%.2f\n"
            "sl_bloom=%.2f\n"
            "sl_neon_boost=%.2f\n"
            "sl_black_level=%.2f\n"
            "sl_hdr_white=%.2f\n"
            "sl_color_temp=%.2f\n"
            "sl_shadow_dist=%.2f\n"
            "sl_lod_mult=%.2f\n",
            (double)cfg->sl_saturation, (double)cfg->sl_contrast, (double)cfg->sl_exposure,
            (double)cfg->sl_bloom, (double)cfg->sl_neon_boost, (double)cfg->sl_black_level,
            (double)cfg->sl_hdr_white, (double)cfg->sl_color_temp, (double)cfg->sl_shadow_dist,
            (double)cfg->sl_lod_mult);
    }

    fclose(f);
    return 0;
}

int vt_config_to_json(const struct vt_config *cfg, char *buf, size_t cap) {
    return snprintf(buf, cap,
        "{\"fps\":%u,\"res_pct\":%u,\"refresh_hz\":%u,\"output_res\":%u,"
        "\"pro_highres\":%u,\"base_highres\":%u,\"pro_rt_half\":%u,\"pro_taa2u\":%u,"
        "\"low_shadows\":%u,\"low_reflections\":%u,\"low_volumetric\":%u,"
        "\"lod_scale\":%u,\"low_bvh\":%u,\"motion_blur\":%u,\"close_fix\":%u,"
        "\"weather_fix\":%u,\"fg\":%u,\"atw\":%u,\"lfc\":%u,"
        "\"web_port\":%u,\"preset\":%u,\"auto_fps\":%u,\"drs\":%u,"
        "\"lod_lock\":%u,\"sky_fix\":%u,\"quality_lock\":%u,"
        "\"no_vignette\":%u,\"no_grain\":%u,\"no_ca\":%u}",
        cfg->fps, cfg->res_pct, cfg->refresh_hz, cfg->output_res,
        cfg->pro_highres, cfg->base_highres, cfg->pro_rt_half, cfg->pro_taa2u,
        cfg->low_shadows, cfg->low_reflections, cfg->low_volumetric,
        cfg->lod_scale, cfg->low_bvh, cfg->motion_blur, cfg->close_fix,
        cfg->weather_fix, cfg->fg, cfg->atw, cfg->lfc,
        cfg->web_port, cfg->preset, cfg->auto_fps, cfg->drs,
        cfg->lod_lock, cfg->sky_fix, cfg->quality_lock,
        cfg->no_vignette, cfg->no_grain, cfg->no_ca);
}
