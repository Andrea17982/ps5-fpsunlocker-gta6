/* Host self-check for lfc_sched.h: cc -Wall -Wextra -Werror -I../lfc test_lfc_sched.c && ./a.out */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "lfc_sched.h"

int main(void) {
    /* Flip-rate controller on a 120 Hz VRR link (8.34 .. 20.85 ms). */
    struct lfc_rate_ctl rc;
    unsigned i, changes;
    uint32_t r;

    assert(lfc_median3(1u, 2u, 3u) == 2u && lfc_median3(3u, 1u, 2u) == 2u &&
           lfc_median3(2u, 3u, 1u) == 2u && lfc_median3(5u, 5u, 1u) == 5u);

    /* Steady 29.5 ms frames under the game's rate 1 (window 16.7 .. 29.2): the
     * screen shows 37.6 / 21.5 alternating, the render time is still 29.5.
     * Goes to rate 2 once and stays. */
    lfc_rate_reset(&rc, 1u);
    for (i = 0, changes = 0; i < 200; i++) {
        uint32_t dt = (rc.rate == 1u) ? ((i & 1u) ? 21500u : 37600u) : 29500u;
        uint32_t wait = (rc.rate == 1u && !(i & 1u)) ? 8120u : 20u;
        r = rc.rate;
        if (lfc_rate_step(&rc, dt, wait, 0u) != r)
            changes++;
    }
    assert(rc.rate == 2u && changes == 1u);

    /* Rates change a third of the way into the overlap of their windows: 26.4 ms
     * between rates 1 and 2. */
    assert(lfc_crossover_us(1u) == 26416u && lfc_crossover_us(2u) == 34758u);
    for (i = 0; i < 20; i++) lfc_rate_step(&rc, 27100u, 20u, 0u);
    assert(rc.rate == 2u);
    for (i = 0; i < 20; i++) lfc_rate_step(&rc, 25700u, 20u, 0u);
    assert(rc.rate == 1u);
    for (i = 0; i < 20; i++) lfc_rate_step(&rc, 26600u, 20u, 0u);
    assert(rc.rate == 1u); /* inside the noise band: stays */
    for (i = 0; i < 20; i++) lfc_rate_step(&rc, 27100u, 20u, 0u);
    assert(rc.rate == 2u);

    /* The game speeds up to 22 ms while held at rate 2: frames are pinned to the
     * 25.0 ms window edge and queue. Steps down to rate 1 and stays there. */
    for (i = 0, changes = 0; i < 200; i++) {
        r = rc.rate;
        if (rc.rate == 2u)
            lfc_rate_step(&rc, 25020u, 20u + 3000u * (i + 1u), 0u);
        else
            lfc_rate_step(&rc, 22000u, 20u, 0u);
        if (rc.rate != r)
            changes++;
    }
    assert(rc.rate == 1u && changes == 1u);

    /* The game's own rate is a floor: a 60 FPS cap (rate 1) stays a cap even with
     * frames queueing behind it. Without the floor the same input unlocks it. */
    lfc_rate_reset(&rc, 1u);
    for (i = 0; i < 50; i++)
        assert(lfc_rate_step(&rc, 16680u, 9000u, 1u) == 1u);
    for (i = 0; i < 50; i++)
        lfc_rate_step(&rc, 16680u, 9000u, 0u);
    assert(rc.rate == 0u);

    /* One hitch moves nothing. */
    lfc_rate_reset(&rc, 1u);
    for (i = 0; i < 20; i++) lfc_rate_step(&rc, 22000u, 20u, 0u);
    lfc_rate_step(&rc, 80000u, 20u, 0u);
    for (i = 0; i < 20; i++)
        assert(lfc_rate_step(&rc, 22000u, 20u, 0u) == 1u);
    /* A gap of LFC_STALL_US or more starts the measurement over: it takes three new
     * frames to move the rate. */
    lfc_rate_step(&rc, 400000u, 20u, 0u);
    assert(lfc_rate_step(&rc, 29500u, 20u, 0u) == 1u && lfc_rate_step(&rc, 29500u, 20u, 0u) == 1u);
    assert(lfc_rate_step(&rc, 29500u, 20u, 0u) == 2u);

    /* Never past the limits. */
    lfc_rate_reset(&rc, 3u);
    for (i = 0; i < 50; i++)
        assert(lfc_rate_step(&rc, 60000u, 20u, 0u) == 3u);
    lfc_rate_reset(&rc, 0u);
    for (i = 0; i < 50; i++)
        assert(lfc_rate_step(&rc, LFC_LINK_MIN_US, 5000u, 0u) == 0u);

    puts("all LFC flip-rate checks passed");
    return 0;
}
