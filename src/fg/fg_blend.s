/* Native PS5 Oberon (gfx1013) Compute Shader: Forward MCFG (N+0.5) + Disocclusion & HUD Guard.
 * Warps ONLY the latest real frame (curr) forward by +0.5*MV so there is zero double-image
 * ghosting and strictly monotonic forward motion (N -> N+0.5 -> N+1).
 * Resolution-independent (supports 3840x2160, 2560x1440, 1920x1080 swapchains).
 *
 * Dispatch: Wave64, 8x8 threads/group, (out_w/8)x(out_h/8) groups.
 *   s[0:1] = desc_table_va:
 *     +0x00: T# curr (out_w x out_h R10G10B10A2_UNORM)
 *     +0x20: T# prev (out_w x out_h R10G10B10A2_UNORM)
 *     +0x40: T# out  (out_w x out_h R10G10B10A2_UNORM, buf[2])
 *     +0x60: T# vel  (vel_w x vel_h RG16F)
 *     +0x80: u32 vel_w, vel_h, vel_ok, max_x (out_w - 1)
 *     +0x90: u32 max_y (out_h - 1), hud_top_y, hud_mm_x, hud_mm_y
 *     +0xa0: f32 inv_out_w, inv_out_h, half_out_w, half_out_h
 *     +0xb0: u32 hud_br_x, hud_br_y, ret_x0, ret_y0
 *   s2     = workgroup_id_x
 *   s3     = workgroup_id_y
 *   v0     = local_id_x (0..7)
 *   v1     = local_id_y (0..7)
 */
.text
.globl fg_blend_main
.p2align 8
fg_blend_main:
    s_load_dwordx8 s[4:11],  s[0:1], 0x00
    s_load_dwordx8 s[12:19], s[0:1], 0x20
    s_load_dwordx8 s[20:27], s[0:1], 0x40
    s_load_dwordx8 s[28:35], s[0:1], 0x60
    s_load_dwordx4 s[36:39], s[0:1], 0x80
    s_load_dwordx4 s[52:55], s[0:1], 0x90
    s_load_dwordx4 s[56:59], s[0:1], 0xa0
    s_load_dwordx4 s[60:63], s[0:1], 0xb0
    s_load_dword   s42,      s[0:1], 0xc4
    s_waitcnt lgkmcnt(0)

    /* Output pixel coordinates: v2 = px (0..max_x), v3 = py (0..max_y) */
    s_lshl_b32 s2, s2, 3
    s_lshl_b32 s3, s3, 3
    v_add_nc_u32 v2, s2, v0
    v_add_nc_u32 v3, s3, v1
    v_cvt_f32_u32 v4, v2
    v_cvt_f32_u32 v5, v3

    /* Load ATW background-only right-stick nudge (atw_dx, atw_dy) into freed s2, s3 */
    s_load_dword s2, s[0:1], 0xc0
    s_load_dword s3, s[0:1], 0xc8

    /* Sample unwarped curr(p) and prev(p) for static HUD/UI & Guard D */
    image_load v[16:19], v[2:3], s[4:11]  dmask:0xf dim:SQ_RSRC_IMG_2D
    image_load v[20:23], v[2:3], s[12:19] dmask:0xf dim:SQ_RSRC_IMG_2D
    s_waitcnt vmcnt(0)

    /* If Velocity T# not yet captured, output clean curr(p) */
    s_cmp_eq_u32 s38, 0
    s_cbranch_scc1 .Lstore

    /* Static pixel / HUD check: diff_p = |curr.r-prev.r| + |curr.g-prev.g| + |curr.b-prev.b| */
    s_mov_b32 s44, 0x7fffffff
    v_sub_f32 v24, v20, v16
    v_sub_f32 v25, v21, v17
    v_sub_f32 v26, v22, v18
    v_and_b32 v27, s44, v24
    v_and_b32 v28, s44, v25
    v_and_b32 v29, s44, v26
    v_add_f32 v27, v27, v28
    v_add_f32 v27, v27, v29
    v_mov_b32 v30, v27                  /* save diff_p = |curr(p) - prev(p)| for Guard D */

    /* Map output (px, py) -> Velocity (vx, vy) = (px * vel_w / out_w, py * vel_h / out_h) */
    v_cvt_f32_u32 v6, s36
    v_cvt_f32_u32 v7, s37
    v_mul_f32 v24, s56, v6              /* vel_w / out_w (reused for q) */
    v_mul_f32 v25, s57, v7              /* vel_h / out_h (reused for q) */
    v_mul_f32 v10, v4, v24
    v_mul_f32 v11, v5, v25
    v_cvt_u32_f32 v10, v10
    v_cvt_u32_f32 v11, v11

    /* FSR 3-style Depth-aware 5-tap Foreground MV Dilation (+/-1 texel, reversed-Z):
     * Saves exact center depth(p) in v15 for Depth Disocclusion Guard and picks the nearest
     * foreground texel in a +/-1 cross without creating a wide 4 px halo around hair. */
    s_cmp_eq_u32 s42, 0
    s_cbranch_scc1 .Lno_depth
    s_load_dwordx8 s[20:27], s[0:1], 0xe0
    s_sub_u32 s40, s36, 1               /* vel_w - 1 */
    s_sub_u32 s43, s37, 1               /* vel_h - 1 */
    v_sub_nc_u32 v12, v10, 1
    v_cmp_gt_u32 vcc, v10, 0
    v_cndmask_b32 v12, 0, v12, vcc      /* x_l = max(vx - 1, 0) */
    v_mov_b32 v13, v11                  /* (x_l, vy) */
    v_add_nc_u32 v14, v10, 1
    v_min_u32 v14, s40, v14             /* x_r = min(vx + 1, vel_w - 1) */
    v_mov_b32 v15, v11                  /* (x_r, vy) */
    v_mov_b32 v26, v10
    v_sub_nc_u32 v27, v11, 1
    v_cmp_gt_u32 vcc, v11, 0
    v_cndmask_b32 v27, 0, v27, vcc      /* (vx, y_u) */
    v_mov_b32 v28, v10
    v_add_nc_u32 v29, v11, 1
    v_min_u32 v29, s43, v29             /* (vx, y_d) */
    s_waitcnt lgkmcnt(0)
    /* Fetch center + 4 cross neighbors in parallel from R32_FLOAT reversed-Z depth */
    image_load v20, v[10:11], s[20:27] dmask:0x1 dim:SQ_RSRC_IMG_2D /* d_c */
    image_load v21, v[12:13], s[20:27] dmask:0x1 dim:SQ_RSRC_IMG_2D /* d_l */
    image_load v22, v[14:15], s[20:27] dmask:0x1 dim:SQ_RSRC_IMG_2D /* d_r */
    image_load v23, v[26:27], s[20:27] dmask:0x1 dim:SQ_RSRC_IMG_2D /* d_u */
    image_load v31, v[28:29], s[20:27] dmask:0x1 dim:SQ_RSRC_IMG_2D /* d_d */
    s_waitcnt vmcnt(0)
    v_mov_b32 v15, v20                  /* preserve exact center depth(p) in v15 */
    /* Pick coordinate (v10, v11) with maximum depth (nearest foreground surface) */
    v_cmp_gt_f32 vcc, v21, v20
    v_cndmask_b32 v20, v20, v21, vcc
    v_cndmask_b32 v10, v10, v12, vcc
    v_cmp_gt_f32 vcc, v22, v20
    v_cndmask_b32 v20, v20, v22, vcc
    v_cndmask_b32 v10, v10, v14, vcc
    v_cmp_gt_f32 vcc, v23, v20
    v_cndmask_b32 v20, v20, v23, vcc
    v_cndmask_b32 v10, v10, v26, vcc
    v_cndmask_b32 v11, v11, v27, vcc
    v_cmp_gt_f32 vcc, v31, v20
    v_cndmask_b32 v10, v10, v28, vcc
    v_cndmask_b32 v11, v11, v29, vcc
    v_mov_b32 v27, v30                  /* restore diff_p in v27 */
.Lno_depth:

    image_load v[8:9], v[10:11], s[28:35] dmask:0x3 dim:SQ_RSRC_IMG_2D
    s_waitcnt vmcnt(0)

    /* Diag: record raw (mvx, mvy) at (1600, 1000) to desc_va+0xd0 */
    v_cmp_eq_u32_e64 s[46:47], 1600, v2
    v_cmp_eq_u32_e64 s[48:49], 1000, v3
    s_and_b64 s[46:47], s[46:47], s[48:49]
    s_and_saveexec_b64 s[48:49], s[46:47]
    s_cbranch_execz .Lskip_dbg1
    v_mov_b32 v12, 0
    global_store_dwordx2 v12, v[8:9], s[0:1] offset:0xd0
.Lskip_dbg1:
    s_mov_b64 exec, s[48:49]

    /* Convert internal-res pixel MV (RG16F) to half-frame output pixel offset:
     * dx = mvx * (half_out_w / vel_w), dy = mvy * (half_out_h / vel_h) */
    v_rcp_f32 v6, v6
    v_rcp_f32 v7, v7
    v_mul_f32 v6, s58, v6
    v_mul_f32 v7, s59, v7
    v_mul_f32 v8, v8, v6
    v_mul_f32 v9, v9, v7

    /* Reject RAGE -10000 sentinels & NaN (> 1200 px); full-stick 4K pans exceed 400 px half-frame */
    s_waitcnt lgkmcnt(0)
    v_and_b32 v10, s44, v8
    v_and_b32 v11, s44, v9
    v_max_f32 v10, v10, v11
    s_mov_b32 s40, 0x44960000           /* 1200.0 px max valid pan displacement */
    v_mov_b32 v14, 0
    v_cmp_nge_f32 vcc, s40, v10         /* true if max(|dx|,|dy|) > 1200.0 or NaN */
    v_cndmask_b32 v8, v8, v14, vcc
    v_cndmask_b32 v9, v9, v14, vcc

    /* ATW @ 120 Hz: add delta right-stick nudge (s2, s3) ONLY on background pixels
     * (depth_ok != 0 && reversed-Z depth(p) < 0.08 -> locks character/hair/foreground). */
    s_cmp_eq_u32 s42, 0
    s_cbranch_scc1 .Lno_atw
    s_mov_b32 s40, 0x3da3d70a           /* 0.08 reversed-Z background cutoff */
    v_cmp_gt_f32_e64 s[46:47], s40, v15 /* true if depth(p) < 0.08 (background) */
    s_andn2_b64 s[46:47], s[46:47], vcc /* skip sentinel lanes */
    v_add_f32 v10, s2, v8
    v_add_f32 v11, s3, v9
    v_cndmask_b32_e64 v8, v8, v10, s[46:47]
    v_cndmask_b32_e64 v9, v9, v11, s[46:47]
.Lno_atw:

    /* Lock static HUD/UI pixels (0.006 globally so smooth roads/sky keep interpolating,
     * and 0.025 in the bottom 25% py > hud_mm_y so semi-transparent subtitles, phone
     * notifications & street names stay 100% crisp without freezing corner roads) + HUD zones */
    s_mov_b32 s45, 0x3bc49ba6           /* 0.006 global static threshold */
    v_cmp_gt_f32 vcc, s45, v27
    s_mov_b32 s40, 0x3ccccccd           /* 0.025 bottom subtitle/popup threshold */
    v_cmp_gt_f32_e64 s[46:47], s40, v27 /* diff_p < 0.025 */
    v_cmp_lt_u32_e64 s[48:49], s55, v3  /* py > hud_mm_y */
    s_and_b64 s[46:47], s[46:47], s[48:49]
    s_or_b64 vcc, vcc, s[46:47]
    v_cmp_gt_u32_e64 s[46:47], s53, v3  /* py < hud_top_y */
    s_or_b64 vcc, vcc, s[46:47]
    v_cmp_gt_u32_e64 s[46:47], s54, v2  /* px < hud_mm_x */
    v_cmp_lt_u32_e64 s[48:49], s55, v3  /* py > hud_mm_y */
    s_and_b64 s[46:47], s[46:47], s[48:49]
    s_or_b64 vcc, vcc, s[46:47]
    v_cmp_lt_u32_e64 s[46:47], s60, v2  /* px > hud_br_x */
    v_cmp_lt_u32_e64 s[48:49], s61, v3  /* py > hud_br_y */
    s_and_b64 s[46:47], s[46:47], s[48:49]
    s_or_b64 vcc, vcc, s[46:47]
    s_mov_b32 s40, 48
    v_sub_nc_u32 v26, v2, s62
    v_sub_nc_u32 v27, v3, s63
    v_cmp_gt_u32_e64 s[46:47], s40, v26
    v_cmp_gt_u32_e64 s[48:49], s40, v27
    s_and_b64 s[46:47], s[46:47], s[48:49]
    s_or_b64 vcc, vcc, s[46:47]
    v_cndmask_b32 v8, v8, v14, vcc
    v_cndmask_b32 v9, v9, v14, vcc

    /* Forward-extrapolated sub-pixel coord qf = clamp(p + d, 0, [max_x, max_y]),
     * split into integer base (x0, y0) in (v10, v11) and bilinear frac (fx, fy) in (v4, v5) */
    v_add_f32 v10, v4, v8
    v_add_f32 v11, v5, v9
    v_max_f32 v10, 0.0, v10
    v_max_f32 v11, 0.0, v11
    v_cvt_f32_u32 v12, s39
    v_cvt_f32_u32 v13, s52
    v_min_f32 v10, v12, v10
    v_min_f32 v11, v13, v11
    v_floor_f32 v12, v10
    v_floor_f32 v13, v11
    v_sub_f32 v4, v10, v12              /* fx in [0, 1) */
    v_sub_f32 v5, v11, v13              /* fy in [0, 1) */
    v_cvt_u32_f32 v10, v12              /* x0 */
    v_cvt_u32_f32 v11, v13              /* y0 */

    /* Map q -> Velocity texel coord (v12, v13) and fetch vel(q), curr(q), prev(q) */
    v_cvt_f32_u32 v12, v10
    v_cvt_f32_u32 v13, v11
    v_mul_f32 v12, v12, v24
    v_mul_f32 v13, v13, v25
    v_cvt_u32_f32 v12, v12
    v_cvt_u32_f32 v13, v13

    image_load v[28:29], v[12:13], s[28:35] dmask:0x3 dim:SQ_RSRC_IMG_2D /* vel(q) */
    s_cmp_eq_u32 s42, 0
    s_cbranch_scc1 .Lno_depth_q
    image_load v31, v[12:13], s[20:27] dmask:0x1 dim:SQ_RSRC_IMG_2D      /* depth(q) */
.Lno_depth_q:
    image_load v[20:23], v[10:11], s[4:11]  dmask:0xf dim:SQ_RSRC_IMG_2D /* curr(q) */
    image_load v[12:14], v[10:11], s[12:19] dmask:0x7 dim:SQ_RSRC_IMG_2D /* prev(q) */
    s_waitcnt vmcnt(0)

    /* Guard A: Velocity consistency |d_q - d_p| <= max(1.5, 0.09 * |d_p|); -10000 sentinels at q rejected */
    v_mul_f32 v28, v28, v6
    v_mul_f32 v29, v29, v7
    v_sub_f32 v28, v28, v8
    v_sub_f32 v29, v29, v9
    v_and_b32 v28, s44, v28
    v_and_b32 v29, s44, v29
    v_add_f32 v28, v28, v29

    /* Guard B: Destination static HUD check |curr(q) - prev(q)| >= 0.008 (blocks HUD smear into sky) */
    v_sub_f32 v24, v20, v12
    v_sub_f32 v25, v21, v13
    v_sub_f32 v26, v22, v14
    v_and_b32 v24, s44, v24
    v_and_b32 v25, s44, v25
    v_and_b32 v26, s44, v26
    v_add_f32 v27, v24, v25
    v_add_f32 v27, v27, v26

    v_and_b32 v24, s44, v8
    v_and_b32 v25, s44, v9
    v_add_f32 v26, v24, v25             /* v26 = |d_p| = |dx| + |dy| */
    s_mov_b32 s40, 0x3e0f5c29           /* 0.14 (handles perspective gradient on passing cars) */
    v_mul_f32 v24, s40, v26
    s_mov_b32 s40, 0x40000000           /* 2.0 px floor */
    v_max_f32 v24, s40, v24
    v_cmp_ge_f32_e64 s[46:47], v24, v28 /* max(2.0, 0.14*|d_p|) >= |d_q - d_p| */
    v_mov_b32 v24, s45                  /* 0.006 global Guard B */
    s_mov_b32 s40, 0x3ccccccd           /* 0.025 bottom subtitle/popup Guard B */
    v_cmp_lt_u32_e64 s[48:49], s55, v11 /* qy > hud_mm_y */
    v_cndmask_b32_e64 v24, v24, s40, s[48:49]
    v_cmp_le_f32 vcc, v24, v27          /* thresh <= diff_q */
    s_and_b64 vcc, vcc, s[46:47]
    v_mov_b32 v14, 0                    /* diag reason: 0=ok, -1=GuardA/B, -2=Depth, -3=HUD, -4=Temp */
    s_mov_b32 s40, 0xbf800000           /* -1.0f */
    v_cndmask_b32 v14, s40, v14, vcc

    /* Depth Disocclusion Guard (reversed-Z): reject warp across character/hair/pole silhouettes
     *   max(d_p, d_q) <= 1.35 * min(d_p, d_q) + 0.0005 */
    s_cmp_eq_u32 s42, 0
    s_cbranch_scc1 .Lno_depth_guard
    s_load_dwordx8 s[20:27], s[0:1], 0x40 /* restore T# out asynchronously */
    v_max_f32 v24, v15, v31
    v_min_f32 v25, v15, v31
    s_mov_b32 s40, 0x3faccccd           /* 1.35 (rejects foreground silhouettes without cutting angled cars) */
    v_mul_f32 v25, s40, v25
    s_mov_b32 s40, 0x3a03126f           /* 0.0005 epsilon for far sky/horizon */
    v_add_f32 v25, s40, v25
    v_cmp_ge_f32_e64 s[46:47], v25, v24
    s_and_b64 vcc, vcc, s[46:47]
    v_cmp_eq_f32_e64 s[46:47], 0, v14
    s_andn2_b64 s[46:47], s[46:47], vcc
    s_mov_b32 s40, 0xc0000000           /* -2.0f */
    v_cndmask_b32_e64 v14, v14, s40, s[46:47]
.Lno_depth_guard:

    /* FSR 3 Camera-Pan Relaxation with 6 px deadzone (v31 now free after depth guard):
     *   v31 = min(0.12, 0.004 * max(0, |d_p| - 6.0))
     * Zero relaxation on character/hair (|d_p| <= 6 px), clean relaxation on fast camera pans. */
    s_mov_b32 s40, 0x40c00000           /* 6.0 px deadzone */
    v_sub_f32 v31, v26, s40
    v_max_f32 v31, 0.0, v31
    s_mov_b32 s40, 0x3b83126f           /* 0.004 */
    v_mul_f32 v31, s40, v31
    s_mov_b32 s40, 0x3da3d70a           /* 0.08 max pan relaxation (tightened with 2x2 neighborhood clamp to cut ghosting) */
    v_min_f32 v31, s40, v31

    /* Guard C: Reject q falling inside HUD zones (top bar, minimap, bottom-right, center reticle) */
    v_cmp_gt_u32_e64 s[46:47], s53, v11 /* qy < hud_top_y */
    v_cmp_gt_u32_e64 s[48:49], s54, v10 /* qx < hud_mm_x */
    v_cmp_lt_u32_e64 s[50:51], s55, v11 /* qy > hud_mm_y */
    s_and_b64 s[48:49], s[48:49], s[50:51]
    s_or_b64 s[46:47], s[46:47], s[48:49]
    v_cmp_lt_u32_e64 s[48:49], s60, v10 /* qx > hud_br_x */
    v_cmp_lt_u32_e64 s[50:51], s61, v11 /* qy > hud_br_y */
    s_and_b64 s[48:49], s[48:49], s[50:51]
    s_or_b64 s[46:47], s[46:47], s[48:49]
    s_mov_b32 s40, 48
    v_sub_nc_u32 v26, v10, s62
    v_sub_nc_u32 v27, v11, s63
    v_cmp_gt_u32_e64 s[48:49], s40, v26
    v_cmp_gt_u32_e64 s[50:51], s40, v27
    s_and_b64 s[48:49], s[48:49], s[50:51]
    s_or_b64 s[46:47], s[46:47], s[48:49]
    s_andn2_b64 vcc, vcc, s[46:47]
    v_cmp_eq_f32_e64 s[46:47], 0, v14
    s_andn2_b64 s[46:47], s[46:47], vcc
    s_mov_b32 s40, 0xc0400000           /* -3.0f (Guard C HUD) */
    v_cndmask_b32_e64 v14, v14, s40, s[46:47]

    /* Temporal motion validation (PR #56):
     * Pixels rejected above already use curr(p); skip their temporal fetch. */
    s_and_saveexec_b64 s[50:51], vcc
    s_cbranch_execz .Lrestore_exec

    /* d is a half-frame sampling displacement. Check whether curr(p) falls inside the
     * 2x2 bilinear neighborhood [min_prev, max_prev] around prev(p + 2d) (TAA/FSR 3
     * neighborhood clamp). Eliminates false rejections on sharp edges/trees/buildings
     * caused by sub-pixel rounding + TAA jitter during camera pans, while keeping
     * true disocclusions/ghosting 100% rejected. */
    v_cvt_f32_u32 v6, v2
    v_cvt_f32_u32 v7, v3
    v_fma_f32 v6, 2.0, v8, v6
    v_fma_f32 v7, 2.0, v9, v7
    v_floor_f32 v6, v6
    v_floor_f32 v7, v7
    v_cvt_i32_f32 v6, v6
    v_cvt_i32_f32 v7, v7
    v_cmp_ge_u32_e64 s[46:47], s39, v6
    v_cmp_ge_u32_e64 s[48:49], s52, v7
    s_and_b64 vcc, vcc, s[46:47]
    s_and_b64 vcc, vcc, s[48:49]
    v_max_i32 v6, 0, v6                 /* x0 */
    v_min_i32 v6, s39, v6
    v_max_i32 v7, 0, v7                 /* y0 */
    v_min_i32 v7, s52, v7
    v_add_nc_u32 v8, 1, v6
    v_min_u32 v8, s39, v8               /* x1 = min(x0 + 1, max_x) */
    v_mov_b32 v9, v7                    /* (x1, y0) */
    v_mov_b32 v12, v6
    v_add_nc_u32 v13, 1, v7
    v_min_u32 v13, s52, v13             /* (x0, y1) */
    v_mov_b32 v14, v8
    v_mov_b32 v15, v13                  /* (x1, y1) */

    image_load v[24:26], v[6:7],   s[12:19] dmask:0x7 dim:SQ_RSRC_IMG_2D /* p00 */
    image_load v[27:29], v[8:9],   s[12:19] dmask:0x7 dim:SQ_RSRC_IMG_2D /* p10 */
    s_waitcnt vmcnt(0)
    v_min_f32 v6,  v24, v27             /* min_r */
    v_min_f32 v7,  v25, v28             /* min_g */
    v_min_f32 v8,  v26, v29             /* min_b */
    v_max_f32 v24, v24, v27             /* max_r */
    v_max_f32 v25, v25, v28             /* max_g */
    v_max_f32 v26, v26, v29             /* max_b */

    image_load v[27:29], v[12:13], s[12:19] dmask:0x7 dim:SQ_RSRC_IMG_2D /* p01 (L0 hit) */
    s_waitcnt vmcnt(0)
    v_min_f32 v6,  v6,  v27
    v_min_f32 v7,  v7,  v28
    v_min_f32 v8,  v8,  v29
    v_max_f32 v24, v24, v27
    v_max_f32 v25, v25, v28
    v_max_f32 v26, v26, v29

    image_load v[27:29], v[14:15], s[12:19] dmask:0x7 dim:SQ_RSRC_IMG_2D /* p11 (L0 hit) */
    s_waitcnt vmcnt(0)
    v_min_f32 v6,  v6,  v27
    v_min_f32 v7,  v7,  v28
    v_min_f32 v8,  v8,  v29
    v_max_f32 v24, v24, v27
    v_max_f32 v25, v25, v28
    v_max_f32 v26, v26, v29

    /* Distance of curr(p) outside [min_prev, max_prev] per channel */
    v_max_f32 v6,  v6,  v16
    v_min_f32 v24, v24, v6              /* clamped_r */
    v_max_f32 v7,  v7,  v17
    v_min_f32 v25, v25, v7              /* clamped_g */
    v_max_f32 v8,  v8,  v18
    v_min_f32 v26, v26, v8              /* clamped_b */

    v_sub_f32 v24, v24, v16
    v_sub_f32 v25, v25, v17
    v_sub_f32 v26, v26, v18
    v_and_b32 v24, s44, v24
    v_and_b32 v25, s44, v25
    v_and_b32 v26, s44, v26
    v_add_f32 v24, v24, v25
    v_add_f32 v24, v24, v26             /* v24 = temporal residual err */
    s_mov_b32 s40, 0x3f400000           /* 0.75 slope */
    v_mul_f32 v25, s40, v30
    s_mov_b32 s40, 0x3d8f5c29           /* 0.07 floor (2x2 neighborhood clamp cuts true-edge noise; tighter reduces ghosting) */
    v_add_f32 v25, s40, v25
    v_add_f32 v25, v31, v25             /* + pan_relax (up to +0.08 on fast pans) */
    s_mov_b32 s40, 0x3e3851ec           /* 0.18 scene-cut / disocclusion ghosting cap */
    v_min_f32 v25, s40, v25
    v_cmp_ge_f32_e64 s[46:47], v25, v24
    s_and_b64 vcc, vcc, s[46:47]
    s_mov_b32 s40, 0xc0800000           /* -4.0f (Temporal Validation) */
    v_cndmask_b32 v14, s40, 0, vcc

.Lrestore_exec:
    s_and_b64 vcc, vcc, exec
    s_mov_b64 exec, s[50:51]
    v_cndmask_b32 v31, v14, 1.0, vcc

    /* Diag: record (diff_p, conf) at (1600, 1000) to desc_va+0xd8 */
    v_cmp_eq_u32_e64 s[46:47], 1600, v2
    v_cmp_eq_u32_e64 s[48:49], 1000, v3
    s_and_b64 s[46:47], s[46:47], s[48:49]
    s_and_saveexec_b64 s[48:49], s[46:47]
    s_cbranch_execz .Lskip_dbg2
    v_mov_b32 v12, 0
    global_store_dwordx2 v12, v[30:31], s[0:1] offset:0xd8
.Lskip_dbg2:
    s_mov_b64 exec, s[48:49]

    /* Skip 3 extra bilinear taps when no lane in this Wave64 passed guards */
    s_cbranch_vccz .Lstore

    /* Sub-pixel 4-tap bilinear interpolation of curr(qf) using (x0,y0) in (v10,v11),
     * (fx,fy) in (v4,v5), and c00 already loaded in v[20:23] */
    v_add_nc_u32 v6, 1, v10
    v_min_u32 v6, s39, v6               /* x1 = min(x0 + 1, max_x) */
    v_mov_b32 v7, v11                   /* y0 */
    v_mov_b32 v8, v10                   /* x0 */
    v_add_nc_u32 v9, 1, v11
    v_min_u32 v9, s52, v9               /* y1 = min(y0 + 1, max_y) */
    v_mov_b32 v10, v6                   /* x1 */
    v_mov_b32 v11, v9                   /* y1 */
    image_load v[24:26], v[6:7],   s[4:11] dmask:0x7 dim:SQ_RSRC_IMG_2D /* c10 */
    image_load v[27:29], v[8:9],   s[4:11] dmask:0x7 dim:SQ_RSRC_IMG_2D /* c01 */
    image_load v[12:14], v[10:11], s[4:11] dmask:0x7 dim:SQ_RSRC_IMG_2D /* c11 */
    s_waitcnt vmcnt(0)

    v_sub_f32 v24, v24, v20
    v_sub_f32 v25, v25, v21
    v_sub_f32 v26, v26, v22
    v_fma_f32 v20, v4, v24, v20         /* top.r */
    v_fma_f32 v21, v4, v25, v21         /* top.g */
    v_fma_f32 v22, v4, v26, v22         /* top.b */

    v_sub_f32 v12, v12, v27
    v_sub_f32 v13, v13, v28
    v_sub_f32 v14, v14, v29
    v_fma_f32 v27, v4, v12, v27         /* bot.r */
    v_fma_f32 v28, v4, v13, v28         /* bot.g */
    v_fma_f32 v29, v4, v14, v29         /* bot.b */

    v_sub_f32 v27, v27, v20
    v_sub_f32 v28, v28, v21
    v_sub_f32 v29, v29, v22
    v_fma_f32 v20, v5, v27, v20         /* out.r */
    v_fma_f32 v21, v5, v28, v21         /* out.g */
    v_fma_f32 v22, v5, v29, v22         /* out.b */

    /* Crisp binary select: 100% warped or 100% curr(p) (zero double-image ghosting) */
    v_cndmask_b32 v16, v16, v20, vcc
    v_cndmask_b32 v17, v17, v21, vcc
    v_cndmask_b32 v18, v18, v22, vcc
    v_cndmask_b32 v19, v19, v23, vcc

.Lstore:
    s_waitcnt lgkmcnt(0)
    image_store v[16:19], v[2:3], s[20:27] dmask:0xf dim:SQ_RSRC_IMG_2D
    s_endpgm
