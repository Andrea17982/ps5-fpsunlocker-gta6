/* fg_host.h -- Host-side Frame Generation runtime installer & telemetry dumper. */
#ifndef FG_HOST_H
#define FG_HOST_H

#include <stdint.h>

int  install_fg_runtime(uint32_t pid, uint64_t base, int *frozen, int *already,
                        uint32_t output_res);
void hook_fg_rt_upscalers(uint32_t pid, uint64_t base);
void wait_and_dump_fg_runtime(uint32_t pid, uint64_t base, uint32_t weather_fix);

#endif /* FG_HOST_H */
