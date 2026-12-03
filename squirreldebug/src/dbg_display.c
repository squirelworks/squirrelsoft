/* Terminal display formatting only. The debugger core keeps the original text. */
#include "dbg_display.h"

static size_t printable_utf8(const unsigned char *p, size_t available) {
    unsigned lead = p[0];
    size_t len = lead >= 0xc2 && lead <= 0xdf ? 2 :
                 lead >= 0xe0 && lead <= 0xef ? 3 :
                 lead >= 0xf0 && lead <= 0xf4 ? 4 : 0;
    if (!len || len > available) return 0;
    for (size_t i = 1; i < len; i++)
        if ((p[i] & 0xc0) != 0x80) return 0;
    unsigned second = p[1];
    if ((lead == 0xc2 && second < 0xa0) || /* C1 controls */
        (lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) ||
        (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second >= 0x90))
        return 0;
    return len;
}

void dbg_display_text(FILE *out, const char *text, size_t len) {
    const unsigned char *p = (const unsigned char *)text;
    while (len) {
        unsigned ch = *p;
        size_t n = ch >= 0x80 ? printable_utf8(p, len) : 0;
        if (n) {
            fwrite(p, 1, n, out);
        } else if (ch == '\r' && len > 1 && p[1] == '\n') {
            fputc('\n', out);
            n = 2;
        } else {
            if (ch == '\t' || ch == '\n' || (ch >= 0x20 && ch < 0x7f))
                fputc(ch, out);
            else
                fprintf(out, "\\x%02X", ch);
            n = 1;
        }
        p += n;
        len -= n;
    }
}
