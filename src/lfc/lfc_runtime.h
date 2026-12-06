/* lfc_runtime.h -- shared ABI between the payload and the injected
 * position-independent low-framerate-compensation runtime (lfc_runtime.c).
 *
 * The blob goes into any clean 64-bit PF_X cave (private app0 PRX .text tail
 * or eboot.bin .text tail fallback) and uses the same XOM-safe 64-bit base
 * discovery scheme (FG_RT_BASE_MAGIC) as FrameGen; its memory is a slot of its
 * own (offsets.h). */
#pragma once
#include <stdint.h>
#include "fg_runtime.h"
#include "lfc_sched.h"

/* Fixed entry-table offsets inside LFC_RUNTIME_BLOB (8-byte aligned tail jumps): */
#define LFC_ENTRY_GET_FLIP_STATUS 0x00u
#define LFC_ENTRY_SET_FLIP_RATE   0x08u

#define LFC_NO_RATE (-1) /* in place of a flip rate: none */

/* The runtime's memory in eboot .bss. The payload fills it in before it hooks the
 * game, switches the runtime off and on afterwards (off) and reads the counters for
 * its log and the Web UI. */
struct lfc_rt_ctx {
    uint32_t off;               /* 1 = leave the game's own rate. First, so that a later
                                 * build of the payload finds it in the same place      */
    uint32_t busy;              /* one caller at a time                                 */
    uint64_t fn_get_flip_st;    /* sceVideoOutGetFlipStatus                             */
    uint64_t fn_set_flip_rate;  /* sceVideoOutSetFlipRate                               */
    uint64_t fn_next_flip_rate; /* what the game's sceVideoOutSetFlipRate import pointed
                                 * at before: the function itself, or the FrameGen
                                 * runtime's hook when that is in the game too. It gets
                                 * the calls while we hold no rate.                     */
    int32_t  game_flip_rate;    /* flip rate the game asked for, or LFC_NO_RATE         */
    int32_t  held_rate;         /* flip rate we hold instead, or LFC_NO_RATE            */
    uint32_t flips;             /* flips seen on screen                                 */
    uint32_t rate_changes;      /* sceVideoOutSetFlipRate calls made by the runtime     */
    int32_t  rate_rc;           /* rc of the last one                                   */
    uint64_t last_count;        /* count and ...                                        */
    uint64_t last_us;           /* ... processTime of the last flip seen                */
    uint64_t tsc_freq;          /* TSC ticks per second                                 */
    struct lfc_rate_ctl ctl;    /* lfc_sched.h state                                    */
};
_Static_assert(LFC_RT_CTX_RVA + sizeof(struct lfc_rt_ctx) <= LFC_RT_CTX_END_RVA,
               "lfc_rt_ctx must stay inside the status page");
