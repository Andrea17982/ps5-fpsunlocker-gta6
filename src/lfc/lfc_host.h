/* lfc_host.h -- Host-side installer & telemetry for the low-framerate-compensation
 * runtime (lfc/lfc_runtime.c). */
#ifndef LFC_HOST_H
#define LFC_HOST_H

#include <stdint.h>

/* Seconds to let other payloads claim their .text caves before LFC picks one
 * (still inside the game's loading screen). */
#define LFC_INSTALL_DELAY_S 10u

/* Switches VRR LFC on: puts the runtime into the game and hooks its
 * sceVideoOutGetFlipStatus and sceVideoOutSetFlipRate imports, or wakes the one
 * that is there already. Safe on a running game, cheap when it is on already.
 * Returns 1 when it is on. */
int  lfc_runtime_start(uint32_t pid, uint64_t base);

/* Switches it off: the runtime stays in the game and hands the flip rate back at the
 * next flip. Does nothing when the runtime is not there. */
void lfc_runtime_stop(uint32_t pid, uint64_t base);

/* One status line in the log once real frames flow. */
void wait_and_dump_lfc_runtime(uint32_t pid, uint64_t base);

#endif /* LFC_HOST_H */
