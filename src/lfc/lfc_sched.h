/* lfc_sched.h -- flip-rate selection for low-framerate compensation (LFC) on a
 * VRR display. No I/O and no globals: shared by the injected runtime
 * (lfc_runtime.c) and the host unit test (test_lfc_sched.c). */
#pragma once
#include <stdint.h>

/* The console's VRR range on a 120 Hz link is 48 to 120 Hz, at the standard 1000/1001
 * video timing. */
#define LFC_LINK_MIN_US   8342u
#define LFC_LINK_MAX_US   20854u

/* With sceVideoOutSetFlipRate(k), the console scans out each frame k times at 8.3 ms
 * before a final VRR refresh (8.3 to 20.9 ms) waits for the next one. So at rate k,
 * a frame is shown as soon as it finishes if it arrives within this window after the
 * previous flip:
 *
 *     rate 0:   8.3 .. 20.9 ms  (120 .. 48 FPS)
 *     rate 1:  16.7 .. 29.2 ms   (60 .. 34 FPS)
 *     rate 2:  25.0 .. 37.5 ms   (40 .. 27 FPS)
 *     rate 3:  33.4 .. 45.9 ms   (30 .. 22 FPS)
 *
 * If a frame arrives after the window closes, the console starts rescanning the
 * previous frame and the new one is delayed, causing judder. If it finishes early,
 * it waits for the window to open, so the flip rate also acts as a frame-rate cap. */
static inline uint32_t lfc_window_lo_us(uint32_t k) {
    return (k + 1u) * LFC_LINK_MIN_US;
}

static inline uint32_t lfc_window_hi_us(uint32_t k) {
    return k * LFC_LINK_MIN_US + LFC_LINK_MAX_US;
}

/* Neighbouring windows overlap:
 *
 *        rate 1         rate 2
 *     -------------|
 *           |--------------------
 *         25.0   29.2 ms
 *
 * The crossover sits a third of the way into the overlap rather than the middle. A
 * frame just past the end of its window waits nearly a full refresh, while one just
 * before the start waits only the difference. Frames also run long far more often
 * than they run short. */
static inline uint32_t lfc_crossover_us(uint32_t k) {
    uint32_t start = lfc_window_lo_us(k + 1u), end = lfc_window_hi_us(k);

    return start + (end - start) / 3u;
}

#define LFC_MAX_RATE      3u       /* console rejects >3                               */
#define LFC_STALL_US      250000u  /* a longer gap is not a frame time                 */
#define LFC_WAIT_UNKNOWN  (~0u)

/* Measured on hardware: applying a rate change right after a flip costs nothing, so
 * hysteresis only needs to cover measurement noise (~0.5 ms). */
#define LFC_NOISE_US      (LFC_LINK_MIN_US / 16u)

struct lfc_rate_ctl {
    uint32_t rate;
    uint32_t render_us[3];   /* last three render times */
    uint32_t seen;           /* render times since the last reset */
    uint32_t prev_wait_us;   /* wait of the previous frame, or LFC_WAIT_UNKNOWN */
};

static inline void lfc_rate_reset(struct lfc_rate_ctl *s, uint32_t rate) {
    s->rate = rate;
    s->seen = 0u;
    s->prev_wait_us = LFC_WAIT_UNKNOWN;
}

static inline uint32_t lfc_median3(uint32_t a, uint32_t b, uint32_t c) {
    if (a > b) { uint32_t t = a; a = b; b = t; }
    if (b > c) b = c;
    return a > b ? a : b;
}

/* How long the game took over a frame.
 *
 * dt_us, the time between two frames appearing on screen, is not it: a frame that
 * misses its window or is early for it appears later than it was finished. Every
 * frame is shown `wait` after it was finished, so the time between two frames being
 * finished is
 *     dt - wait(this frame) + wait(previous frame)
 * Without both waits, dt has to do. */
static inline uint32_t lfc_render_us(uint32_t dt_us, uint32_t wait_us, uint32_t prev_wait_us) {
    if (wait_us != LFC_WAIT_UNKNOWN && prev_wait_us != LFC_WAIT_UNKNOWN) {
        int64_t finished_dt = (int64_t)dt_us - (int64_t)wait_us + (int64_t)prev_wait_us;
        if (finished_dt > 0 && finished_dt < (int64_t)LFC_STALL_US)
            return (uint32_t)finished_dt;
    }
    return dt_us;
}

/* Call after each game flip with dt_us since the previous flip was shown and wait_us
 * spent finished before display (or LFC_WAIT_UNKNOWN). Returns the flip rate to
 * apply next, never below min_rate so the game's own frame-rate cap is preserved. */
static inline uint32_t lfc_rate_step(struct lfc_rate_ctl *s, uint32_t dt_us, uint32_t wait_us,
                                     uint32_t min_rate) {
    uint32_t render_us, frame_us;

    if (dt_us == 0u || dt_us >= LFC_STALL_US) {
        lfc_rate_reset(s, s->rate);
        return s->rate;
    }
    render_us = lfc_render_us(dt_us, wait_us, s->prev_wait_us);
    s->prev_wait_us = wait_us;

    /* The median of the last three, so that a single outlier frame changes nothing. */
    s->render_us[s->seen++ % 3u] = render_us;
    if (s->seen < 3u)
        return s->rate;
    frame_us = lfc_median3(s->render_us[0], s->render_us[1], s->render_us[2]);

    if (s->rate < LFC_MAX_RATE && frame_us > lfc_crossover_us(s->rate) + LFC_NOISE_US)
        s->rate++; /* too slow for this rate */
    else if (s->rate > min_rate && frame_us + LFC_NOISE_US < lfc_crossover_us(s->rate - 1u))
        s->rate--; /* fast enough for the rate below */
    return s->rate;
}
