/* proc_io.h -- Shared process memory I/O & logging interface for ViceTuner modules. */
#ifndef PROC_IO_H
#define PROC_IO_H

#include <stddef.h>
#include <stdint.h>

int  proc_read(uint32_t pid, uint64_t addr, uint8_t *out, uint32_t len);
int  proc_write(uint32_t pid, uint64_t addr, const uint8_t *data, uint32_t len);
void logmsg(const char *lvl, const char *fmt, ...);
int  region_clean_or_matches(const uint8_t *cur, const uint8_t *want, size_t len);

#endif /* PROC_IO_H */
