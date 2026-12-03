#ifndef DBG_DISPLAY_H
#define DBG_DISPLAY_H

#include <stddef.h>
#include <stdio.h>

/* Write text to a human-facing stream. Preserve UTF-8 and ordinary line and
 * tab formatting. Show control and invalid bytes as visible \xNN escapes. */
void dbg_display_text(FILE *out, const char *text, size_t len);

#endif
