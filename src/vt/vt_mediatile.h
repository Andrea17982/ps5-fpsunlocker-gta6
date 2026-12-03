/* vt_mediatile.h -- Native PS5 Media tab WebApp tile installer (VTUN00001). */
#ifndef VT_MEDIATILE_H
#define VT_MEDIATILE_H

#include <stdint.h>

#define VT_TITLE_ID "VTUN00001"

/* Installs / updates the ViceTuner WebApp tile under /user/app/VTUN00001 so it
 * appears in the PS5 Media tab with our logo and opens http://127.0.0.1:<port>/. */
int vt_mediatile_setup(uint16_t web_port,
                       void (*log_fn)(const char *lvl, const char *fmt, ...));

#endif /* VT_MEDIATILE_H */
