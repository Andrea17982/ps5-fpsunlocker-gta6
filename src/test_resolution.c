/* Host self-check for compute_resolution(): cc -DHOST_TEST test_resolution.c && ./a.out */
#define main unlock_main
#include "gtavi-unlockfps.c"
#undef main
#include <assert.h>

static void run(uint32_t pct, uint32_t highres, uint32_t out) {
    g_res_pct = pct; g_pro_highres = highres; g_output_res = out;
    compute_resolution();
    printf("res_pct=%u highres=%u out=%u -> %ux%u scale %.6f heap %u pages\n",
           pct, highres, out, g_res_w, g_res_h, (double)g_scale, g_heap_pages);
}

int main(void) {
    uint32_t pct;
    run(67, 1, 0);  /* mod-4 aligned: exact 2560x1440 */
    assert(g_res_w == 2560 && g_res_h == 1440 && g_heap_pages > HEAP_PAGES_STOCK && g_heap_pages <= 0x3900);
    run(70, 1, 0);  /* measured clean with 0x4000 pages: 2688x1512, no array move */
    assert(g_res_w == 2688 && g_res_h == 1512 && g_heap_pages <= HEAP_PAGES_ARRAY);
    run(80, 1, 0);  /* measured clean: 3072x1728 with 0x5c00 pages (array moved) */
    assert(g_res_w == 3072 && g_res_h == 1728 && g_heap_pages > HEAP_PAGES_ARRAY && g_heap_pages <= 0x5c00);
    run(90, 1, 0);  /* measured clean: 3456x1944 with 0x7880 pages */
    assert(g_res_w == 3456 && g_res_h == 1944 && g_heap_pages <= 0x7900);
    run(100, 1, 0); /* measured clean: native 3840x2160 with 0x9a40 pages */
    assert(g_res_w == 3840 && g_res_h == 2160 && g_heap_pages <= 0x9a40 && g_heap_pages <= HEAP_PAGES_MAX);
    run(60, 1, 0);  /* below stock: no heap change */
    assert(g_res_w == 2304 && g_res_h == 1296 && g_heap_pages == 0);
    run(67, 0, 0);  /* without pro_highres: mod-4 size, no heap */
    assert(g_res_w == 2560 && g_res_h == 1440 && g_heap_pages == 0);
    run(50, 0, 1440);
    assert(g_res_w == 1280 && g_res_h == 720);
    run(67, 0, 1440); /* Issue #25: 1728x972 (even half-res 864x486, no RGB edge speckles) */
    assert(g_res_w == 1728 && g_res_h == 972);
    run(67, 0, 1080);
    assert(g_res_w == 1280 && g_res_h == 720);
    run(0, 1, 0);
    assert(g_scale == 0.0f && g_heap_pages == 0);

    /* Exhaustive check: every res_pct 25..100 on 4K/1440p/1080p must be divisible by 4. */
    for (pct = MIN_RES_PCT; pct <= MAX_RES_PCT; pct++) {
        uint32_t outs[3] = { 0, 1440, 1080 };
        int i;
        for (i = 0; i < 3; i++) {
            g_res_pct = pct; g_pro_highres = 0; g_output_res = outs[i];
            compute_resolution();
            assert((g_res_w & 3u) == 0 && (g_res_h & 3u) == 0);
        }
    }
    {
        int32_t d = 0;
        uint32_t hz = 999u;
        assert(sizeof(FORCE120_CAVE) == 111u);
        assert(NEW_ARRAY_END_RVA <= FORCE120_STATUS_RVA);
        assert(FORCE120_CAVE[7] == 0x4c && FORCE120_CAVE[8] == 0x8d && FORCE120_CAVE[9] == 0x25);
        memcpy(&d, &FORCE120_CAVE[10], 4);
        assert((uint32_t)(FORCE120_CAVE_RVA + 14u + (uint32_t)d) == FORCE120_SYM_RVA);
        memcpy(&d, &FORCE120_CAVE[0x48], 4);
        assert((uint32_t)(FORCE120_CAVE_RVA + 0x50u + (uint32_t)d) == FORCE120_STATUS_RVA);
        memcpy(&d, &FORCE120_CAVE[0x54], 4);
        assert((uint32_t)(FORCE120_CAVE_RVA + 0x59u + (uint32_t)d) == FORCE120_STATUS_RVA);
        memcpy(&d, &FORCE120_CAVE[0x5d], 4);
        assert((uint32_t)(FORCE120_CAVE_RVA + 0x65u + (uint32_t)d) == FORCE120_STATUS_RVA);
        assert(0x18 + (int8_t)FORCE120_CAVE[0x17] == 0x65);
        assert(0x2f + (int8_t)FORCE120_CAVE[0x2e] == 0x52);
        assert(0x46 + (int8_t)FORCE120_CAVE[0x45] == 0x52);
        assert(0x52 + (int8_t)FORCE120_CAVE[0x51] == 0x65);
        assert(0x5b + (int8_t)FORCE120_CAVE[0x5a] == 0x65);
        assert(FORCE120_CAVE[110] == 0xc3);
        {
            uint8_t alt[sizeof(FORCE120_CAVE)];
            build_force120_cave(alt, 0x8f68000u);
            memcpy(&d, &alt[10], 4);
            assert((uint32_t)(0x8f68000u + 14u + (uint32_t)d) == FORCE120_SYM_RVA);
            memcpy(&d, &alt[0x48], 4);
            assert((uint32_t)(0x8f68000u + 0x50u + (uint32_t)d) == FORCE120_STATUS_RVA);
            memcpy(&d, &alt[0x54], 4);
            assert((uint32_t)(0x8f68000u + 0x59u + (uint32_t)d) == FORCE120_STATUS_RVA);
            memcpy(&d, &alt[0x5d], 4);
            assert((uint32_t)(0x8f68000u + 0x65u + (uint32_t)d) == FORCE120_STATUS_RVA);
        }
        assert(parse_refresh_hz("auto", &hz) == 0 && hz == REFRESH_HZ_AUTO);
        assert(parse_refresh_hz(" AUTO # comment\n", &hz) == 0 && hz == REFRESH_HZ_AUTO);
        assert(parse_refresh_hz("60", &hz) == 0 && hz == REFRESH_HZ_60);
        assert(parse_refresh_hz("120", &hz) == 0 && hz == REFRESH_HZ_120);
        assert(parse_refresh_hz("90", &hz) == -1);
        assert(sizeof(struct fg_rt_syms) == 1184u);
        assert(sizeof(struct fg_rt_ctx) == 256u);
        assert(NEW_ARRAY_END_RVA <= FG_RT_CTX_RVA);
        assert(FG_RT_CTX_RVA + sizeof(struct fg_rt_ctx) <= 0xdc87000u);
    }
    puts("all resolution & 120Hz checks passed");
    return 0;
}
