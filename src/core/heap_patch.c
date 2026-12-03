/* heap_patch.c -- Main pool, Pro/Base high-res heap expansion & 181-cycle weather fix. */
#include "heap_patch.h"
#include "patch_data.h"
#include "proc_io.h"

#include <stdlib.h>
#include <string.h>

int verify_main_pool(uint32_t pid, uint64_t base, const char *tag) {
    uint8_t q[8];
    unsigned i;
    for (i = 0; i < 10; i++) {
        uint64_t v;
        if (proc_read(pid, base + POOL_RVAS[i], q, 8))
            return 0;
        memcpy(&v, q, 8);
        if (v != POOL_STOCK) {
            logmsg("WARN", "%s: main pool site %u does not match the supported build", tag, i);
            return 0;
        }
    }
    return 1;
}

int write_main_pool(uint32_t pid, uint64_t base, uint64_t pool_new, const char *tag) {
    uint8_t q[8], cur[8];
    unsigned i;
    memcpy(q, &pool_new, 8);
    for (i = 0; i < 10; i++) {
        if (proc_write(pid, base + POOL_RVAS[i], q, 8) ||
            proc_read(pid, base + POOL_RVAS[i], cur, 8) || memcmp(cur, q, 8)) {
            logmsg("WARN", "%s: main pool write %u failed", tag, i);
            return 0;
        }
    }
    return 1;
}

/* Raise the transient render heap and shrink the main pool by the same amount.
 * Must run before GTAVI creates the heap (process frozen right after it appears).
 * Returns 1 if the heap is (now) large enough for g_res_w x g_res_h, 0 otherwise. */
int apply_highres_heap(uint32_t pid, uint64_t base, uint32_t heap_pages, uint32_t fg_enabled) {
    static const uint8_t heap_stock[9] = { 0x50,0x35,0x00,0x00, 0xbb,0x80,0x2d,0x00,0x00 };
    uint8_t cur[9], q[8], imm[4];
    uint64_t heap_now = 0, extra, pool_new;
    unsigned i;
    int relocate;

    if (!heap_pages)
        return 1;
    if (proc_read(pid, base + HEAP_SIZE_G_RVA, q, 8))
        return 0;
    memcpy(&heap_now, q, 8);
    if (heap_now) {
        logmsg("WARN", "render heap already created (%llu pages): too late to enlarge it",
               (unsigned long long)heap_now);
        return heap_now >= heap_pages;
    }
    if (proc_read(pid, base + HEAP_PAGES_RVA, cur, 9) || memcmp(cur, heap_stock, 9)) {
        logmsg("WARN", "heap size site does not match the supported build");
        return 0;
    }
    if (!verify_main_pool(pid, base, "pro_highres"))
        return 0;
    relocate = heap_pages > HEAP_PAGES_ARRAY;
    if (relocate) {
        static const uint8_t lea1[7] = { 0x4c,0x8d,0x3d,0xcb,0x23,0x5c,0x0a };
        static const uint8_t lea2[7] = { 0x48,0x8d,0x0d,0x66,0x0e,0xea,0x05 };
        uint64_t h2 = 0;
        uint8_t *zero;
        int clean = 0;
        if (proc_read(pid, base + LEA1_RVA, cur, 7) || memcmp(cur, lea1, 7) ||
            proc_read(pid, base + LEA2_RVA, cur, 7) || memcmp(cur, lea2, 7) ||
            proc_read(pid, base + HEAP2_RVA, q, 8)) {
            logmsg("WARN", "page array / heap 2 sites do not match the supported build");
            return 0;
        }
        memcpy(&h2, q, 8);
        if (h2 != HEAP2_STOCK) {
            logmsg("WARN", "heap 2 size is not stock");
            return 0;
        }
        zero = malloc((size_t)heap_pages * 8u);
        if (zero && !proc_read(pid, base + NEW_ARRAY_RVA, zero, heap_pages * 8u)) {
            clean = 1;
            for (i = 0; i < heap_pages * 8u; i++)
                if (zero[i]) { clean = 0; break; }
        }
        free(zero);
        if (!clean) {
            logmsg("WARN", "new page array region is not free");
            return 0;
        }
    }

    extra = (uint64_t)(heap_pages - HEAP_PAGES_STOCK) * 0x10000u + (relocate ? HEAP2_ADD : 0u) +
            (fg_enabled ? 0x02000000ull : 0ull);
    pool_new = POOL_STOCK - ((extra + 0x1fffffu) & ~(uint64_t)0x1fffffu);
    /* Order keeps every partial failure safe: shrink pool first, grow heaps last. */
    if (!write_main_pool(pid, base, pool_new, "pro_highres"))
        return 0; /* heap left stock: the game still boots at stock size */
    if (relocate) {
        static const uint32_t lea_rva[2] = { LEA1_RVA, LEA2_RVA };
        uint64_t h2 = HEAP2_STOCK + HEAP2_ADD;
        for (i = 0; i < 2; i++) {
            put32le(imm, (uint32_t)((int32_t)NEW_ARRAY_RVA - (int32_t)(lea_rva[i] + 7u)));
            if (proc_write(pid, base + lea_rva[i] + 3u, imm, 4) ||
                proc_read(pid, base + lea_rva[i] + 3u, cur, 4) || memcmp(cur, imm, 4)) {
                logmsg("WARN", "page array lea %u write failed", i);
                return 0;
            }
        }
        memcpy(q, &h2, 8);
        if (proc_write(pid, base + HEAP2_RVA, q, 8) ||
            proc_read(pid, base + HEAP2_RVA, cur, 8) || memcmp(cur, q, 8)) {
            logmsg("WARN", "heap 2 write failed");
            return 0;
        }
        logmsg("OK", "page array moved, heap 2 %llu -> %llu MB",
               (unsigned long long)(HEAP2_STOCK >> 20), (unsigned long long)(h2 >> 20));
    }
    put32le(imm, heap_pages);
    if (proc_write(pid, base + HEAP_PAGES_RVA, imm, 4) ||
        proc_read(pid, base + HEAP_PAGES_RVA, cur, 4) || memcmp(cur, imm, 4)) {
        logmsg("WARN", "heap size write failed");
        return 0;
    }
    logmsg("OK", "render heap %u -> %u MB, main pool %llu -> %llu MB",
           HEAP_PAGES_STOCK / 16u, heap_pages / 16u,
           (unsigned long long)(POOL_STOCK >> 20), (unsigned long long)(pool_new >> 20));
    return 1;
}

/* Experimental Base PS5 dynamic heap expansion (base_highres=1):
 *   res_pct <= 75: transient 728 -> 896 MB (+168 MB), heap 2 2718 -> 2974 MB (+256 MB)
 *   res_pct >  75: transient 728 -> 1024 MB (+296 MB), heap 2 2718 -> 3230 MB (+512 MB)
 * Both fit the stock 0x4000 page pointer array without relocation, shrinking the shared
 * main pool by the exact same total. */
int apply_base_highres_heap(uint32_t pid, uint64_t base, uint32_t base_highres,
                            uint32_t res_pct, uint32_t fg_enabled) {
    static const uint8_t heap_stock[9] = { 0x50,0x35,0x00,0x00, 0xbb,0x80,0x2d,0x00,0x00 };
    uint8_t cur[9], q[8], imm[4];
    uint64_t heap_now = 0, h2 = 0, extra, pool_new;
    uint32_t target_pages = (res_pct > 75u) ? BASE_HEAP_PAGES_HI : BASE_HEAP_PAGES_MED;
    uint64_t heap2_add = (res_pct > 75u) ? BASE_HEAP2_ADD_HI : BASE_HEAP2_ADD_MED;

    if (!base_highres)
        return 1;
    if (proc_read(pid, base + HEAP_SIZE_G_RVA, q, 8))
        return 0;
    memcpy(&heap_now, q, 8);
    if (heap_now) {
        logmsg("WARN", "base_highres: render heap already created (%llu pages): too late",
               (unsigned long long)heap_now);
        return heap_now >= target_pages;
    }
    if (proc_read(pid, base + HEAP_PAGES_RVA, cur, 9) || memcmp(cur, heap_stock, 9)) {
        logmsg("WARN", "base_highres: heap size site does not match the supported build");
        return 0;
    }
    if (proc_read(pid, base + BASE_HEAP2_RVA, q, 8))
        return 0;
    memcpy(&h2, q, 8);
    if (h2 != BASE_HEAP2_STOCK) {
        logmsg("WARN", "base_highres: base heap 2 size is not stock");
        return 0;
    }
    if (!verify_main_pool(pid, base, "base_highres"))
        return 0;

    extra = (uint64_t)(target_pages - BASE_HEAP_PAGES_STOCK) * 0x10000u + heap2_add +
            (fg_enabled ? 0x02000000ull : 0ull);
    pool_new = POOL_STOCK - ((extra + 0x1fffffu) & ~(uint64_t)0x1fffffu);
    /* Shrink pool first, grow heaps last so any partial failure stays safe. */
    if (!write_main_pool(pid, base, pool_new, "base_highres"))
        return 0;
    h2 = BASE_HEAP2_STOCK + heap2_add;
    memcpy(q, &h2, 8);
    if (proc_write(pid, base + BASE_HEAP2_RVA, q, 8) ||
        proc_read(pid, base + BASE_HEAP2_RVA, cur, 8) || memcmp(cur, q, 8)) {
        logmsg("WARN", "base_highres: base heap 2 write failed");
        return 0;
    }
    put32le(imm, target_pages);
    if (proc_write(pid, base + BASE_HEAP_PAGES_RVA, imm, 4) ||
        proc_read(pid, base + BASE_HEAP_PAGES_RVA, cur, 4) || memcmp(cur, imm, 4)) {
        logmsg("WARN", "base_highres: base transient heap write failed");
        return 0;
    }
    logmsg("OK", "base_highres: transient %u -> %u MB, heap 2 %llu -> %llu MB, main pool %llu -> %llu MB",
           BASE_HEAP_PAGES_STOCK / 16u, target_pages / 16u,
           (unsigned long long)(BASE_HEAP2_STOCK >> 20), (unsigned long long)(h2 >> 20),
           (unsigned long long)(POOL_STOCK >> 20), (unsigned long long)(pool_new >> 20));
    return 1;
}

/* Full dynamic weather cycle unlock (0x14e7421..0x14e744f + 0x14e749f):
 * Switches the cycle selector from the restricted sunny regional list (0xd7970b8)
 * to all 181 cycles (0xb5) in the master table (0xd7970a8), with zero code cave. */
int apply_weather_cycle_fix(uint32_t pid, uint64_t base, int *already) {
    static const uint8_t orig47[47] = {
        0x48,0x8b,0x74,0xd6,0x08,0x48,0x8d,0x3c,0xbf,0x31,0xd2,0x44,0x0f,0xb7,0x4c,0xfe,
        0x10,0x41,0xf7,0xf1,0x41,0x89,0x57,0x08,0x4c,0x8b,0x44,0xfe,0x08,0x48,0x8b,0x3d,
        0x63,0xfc,0x2a,0x0c,0x41,0x8b,0x04,0x90,0x48,0x8d,0x34,0x80,0x8d,0x42,0xff
    };
    static const uint8_t patch47[47] = {
        0x6b,0xc0,0x43,0x66,0x0f,0x1f,0x44,0x00,0x00,0x31,0xd2,0x41,0xb9,0xb5,0x00,0x00,
        0x00,0x41,0xf7,0xf1,0x0f,0x1f,0x40,0x00,0x0f,0x1f,0x44,0x00,0x00,0x48,0x8b,0x3d,
        0x63,0xfc,0x2a,0x0c,0x89,0xd0,0x66,0x90,0x48,0x8d,0x34,0x80,0x8d,0x42,0x72
    };
    static const uint8_t orig4[4]  = { 0x41,0x8b,0x0c,0x90 };
    static const uint8_t patch4[4] = { 0x89,0xd1,0x66,0x90 };
    uint8_t cur47[47], cur4[4];

    if (proc_read(pid, base + 0x14e7421u, cur47, sizeof(cur47)) ||
        proc_read(pid, base + 0x14e749fu, cur4, sizeof(cur4)))
        return 0;
    if (!memcmp(cur47, patch47, sizeof(patch47)) && !memcmp(cur4, patch4, sizeof(patch4))) {
        if (already) *already = 1;
        return 1;
    }
    if (memcmp(cur47, orig47, sizeof(orig47)) || memcmp(cur4, orig4, sizeof(orig4))) {
        logmsg("WARN", "weather_cycle: bytes at 0x14e7421/0x14e749f do not match stock");
        return 0;
    }
    if (proc_write(pid, base + 0x14e7421u, patch47, sizeof(patch47)) ||
        proc_write(pid, base + 0x14e749fu, patch4, sizeof(patch4)) ||
        proc_read(pid, base + 0x14e7421u, cur47, sizeof(cur47)) ||
        proc_read(pid, base + 0x14e749fu, cur4, sizeof(cur4)) ||
        memcmp(cur47, patch47, sizeof(patch47)) || memcmp(cur4, patch4, sizeof(patch4))) {
        logmsg("WARN", "weather_cycle: write/verify failed");
        return 0;
    }
    logmsg("OK", "weather_cycle patched at 0x%llx + 0x%llx (181-cycle unlock)",
           (unsigned long long)(base + 0x14e7421u), (unsigned long long)(base + 0x14e749fu));
    return 1;
}

