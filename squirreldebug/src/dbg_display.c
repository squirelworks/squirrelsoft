/* Terminal display formatting only. The debugger core keeps the original text. */
#include "dbg_display.h"
#include <string.h>

static size_t utf8_length(unsigned lead) {
    if (lead >= 0xc2 && lead <= 0xdf) return 2;
    if (lead >= 0xe0 && lead <= 0xef) return 3;
    if (lead >= 0xf0 && lead <= 0xf4) return 4;
    return 0;
}

static int printable_utf8_prefix(const unsigned char *p, size_t len) {
    for (size_t i = 1; i < len; i++)
        if ((p[i] & 0xc0) != 0x80) return 0;
    if (len < 2) return 1;
    unsigned lead = p[0];
    unsigned second = p[1];
    if ((lead == 0xc2 && second < 0xa0) || /* C1 controls */
        (lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) ||
        (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second >= 0x90))
        return 0;
    return 1;
}

static size_t display_one(FILE *out, const unsigned char *p, size_t len, int final) {
    unsigned ch = p[0];
    size_t n = utf8_length(ch);
    if (n && printable_utf8_prefix(p, len < n ? len : n)) {
        if (len >= n) {
            fwrite(p, 1, n, out);
            return n;
        }
        if (!final) return 0;
    } else if (ch == '\r') {
        if (len > 1 && p[1] == '\n') {
            fputc('\n', out);
            return 2;
        }
        if (len == 1 && !final) return 0;
    }
    if (ch == '\t' || ch == '\n' || (ch >= 0x20 && ch < 0x7f))
        fputc(ch, out);
    else
        fprintf(out, "\\x%02X", ch);
    return 1;
}

static void drain(FILE *out, DbgDisplay *display, int final) {
    while (display->len) {
        size_t n = display_one(out, display->pending, display->len, final);
        if (!n) return;
        display->len -= n;
        if (display->len)
            memmove(display->pending, display->pending + n, display->len);
    }
}

void dbg_display_feed(FILE *out, DbgDisplay *display, const char *text, size_t len) {
    for (size_t i = 0; i < len; i++) {
        display->pending[display->len++] = (unsigned char)text[i];
        drain(out, display, 0);
    }
}

void dbg_display_finish(FILE *out, DbgDisplay *display) {
    drain(out, display, 1);
}

void dbg_display_text(FILE *out, const char *text, size_t len) {
    DbgDisplay display = {0};
    dbg_display_feed(out, &display, text, len);
    dbg_display_finish(out, &display);
}
