/* fg_host.h -- Host-side Frame Generation runtime installer & telemetry dumper. */
#ifndef FG_HOST_H
#define FG_HOST_H

#include <stddef.h>
#include <stdint.h>

int  install_fg_runtime(uint32_t pid, uint64_t base, int *frozen, int *already,
                        uint32_t output_res);
void hook_fg_rt_upscalers(uint32_t pid, uint64_t base);
void wait_and_dump_fg_runtime(uint32_t pid, uint64_t base, uint32_t weather_fix);

/* Shared with the LFC runtime (lfc/lfc_host.c, gtavi-unlockfps.c): a free spot in the
 * .text tail for a position-independent blob, its FG_RT_CAVE_MAGIC relocation, and
 * whether the FrameGen runtime is already in the game. */
int      find_clean_fg_cave(uint32_t pid, uint64_t base, size_t blob_sz, uint32_t *out_rva);
int      patch_fg_blob_cave_rva(uint8_t *blob, size_t len, uint32_t cave_rva);
uint64_t fg_runtime_cave_va(uint32_t pid, uint64_t base);

#endif /* FG_HOST_H */
