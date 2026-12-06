/* fg_host.h -- Host-side Frame Generation runtime installer & telemetry dumper. */
#ifndef FG_HOST_H
#define FG_HOST_H

#include <stddef.h>
#include <stdint.h>

int  install_fg_runtime(uint32_t pid, uint64_t base, int *frozen, int *already,
                        uint32_t output_res);
void hook_fg_rt_upscalers(uint32_t pid, uint64_t base);
void wait_and_dump_fg_runtime(uint32_t pid, uint64_t base, uint32_t weather_fix);

/* Shared with the LFC runtime (lfc/lfc_host.c, gtavi-unlockfps.c): a free 64-bit
 * PF_X cave (preferring a game-private app0 PRX .text tail, falling back to
 * eboot.bin's .text tail), its FG_RT_BASE_MAGIC relocation, and whether the
 * FrameGen runtime is already in the game. */
int      find_clean_exec_cave(uint32_t pid, uint64_t base,
                              const uint8_t *patched_blob, size_t blob_sz,
                              size_t magic_off, uint64_t *out_va);
int      patch_fg_blob_base(uint8_t *blob, size_t len, uint64_t eboot_base,
                            size_t *out_magic_off);
uint64_t fg_runtime_cave_va(uint32_t pid, uint64_t base);

#endif /* FG_HOST_H */
