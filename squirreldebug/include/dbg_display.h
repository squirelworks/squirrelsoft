#ifndef DBG_DISPLAY_H
#define DBG_DISPLAY_H

#include <stddef.h>
#include <stdio.h>

typedef struct {
    unsigned char pending[4];
    size_t len;
} DbgDisplay;

/* Start with zeroed state and finish at the end of each stream or at a gap. */
void dbg_display_feed(FILE *out, DbgDisplay *display, const char *text, size_t len);
void dbg_display_finish(FILE *out, DbgDisplay *display);

/* Write text to a human-facing stream. Preserve UTF-8 and ordinary line and
 * tab formatting. Show control and invalid bytes as visible \xNN escapes. */
void dbg_display_text(FILE *out, const char *text, size_t len);

#endif
