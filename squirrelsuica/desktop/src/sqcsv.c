/* sqcsv: card → CSV. Original code. */
#include "sqcsv.h"

#include <stdio.h>
#include <string.h>

static void hex8(const uint8_t *b, char *out) {
    for (size_t i = 0; i < 8; i++) sprintf(out + 2 * i, "%02x", b[i]);
}

static void date_of(const SqfHistory *h, char *out, size_t n) {
    if (h->year) snprintf(out, n, "%04d-%02d-%02d", h->year, h->month, h->day);
    else out[0] = 0;
}

static void code_of(int has, uint8_t line, uint8_t sta, char *out, size_t n) {
    if (has) snprintf(out, n, "%02X/%02X", line, sta);
    else out[0] = 0;
}

static const char *station_name(const SqfStation *stations, size_t n, const SqfHistory *h, int exit_side) {
    if (!stations || !n || !(exit_side ? h->has_exit : h->has_enter)) return NULL;
    return exit_side ? sqf_station_resolve(stations, n, h->region, h->exit_line, h->exit_station, 1)
                     : sqf_station_resolve(stations, n, h->region, h->enter_line, h->enter_station, 0);
}

/* RFC 4180-ish: quote when needed; double internal quotes. */
static int csv_field_prefixed(FILE *f, const char *s, int text_prefix) {
    if (!s) s = "";
    int need = text_prefix;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == '"' || *p == ',' || *p == '\n' || *p == '\r') {
            need = 1;
            break;
        }
    }
    if (!need) return fputs(s, f) >= 0 ? 0 : -1;
    if (fputc('"', f) == EOF) return -1;
    if (text_prefix && fputc('\'', f) == EOF) return -1;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == '"') {
            if (fputs("\"\"", f) < 0) return -1;
        } else if (fputc(*p, f) == EOF) {
            return -1;
        }
    }
    return fputc('"', f) == EOF ? -1 : 0;
}

static int csv_field(FILE *f, const char *s) { return csv_field_prefixed(f, s, 0); }

/* The Android exporter skips leading whitespace, controls and Unicode format
 * characters when finding the first significant character. These are the
 * corresponding BMP ranges for UTF-8 station labels. */
static size_t station_ignorable(const unsigned char *p) {
    unsigned cp = p[0];
    if (cp && cp <= 0x20) return 1;
    if (cp == 0x7f) return 1;
    if (cp < 0xc2 || cp > 0xef || (p[1] & 0xc0) != 0x80) return 0;
    size_t n = cp < 0xe0 ? 2 : 3;
    if (n == 2) {
        cp = ((cp & 0x1f) << 6) | (p[1] & 0x3f);
    } else {
        if ((p[2] & 0xc0) != 0x80) return 0;
        cp = ((cp & 0x0f) << 12) | ((p[1] & 0x3f) << 6) | (p[2] & 0x3f);
        if (cp < 0x800) return 0;
    }
    if ((cp >= 0x80 && cp <= 0xa0) || cp == 0xad ||
        (cp >= 0x600 && cp <= 0x605) || cp == 0x61c || cp == 0x6dd ||
        cp == 0x70f || cp == 0x890 || cp == 0x891 || cp == 0x8e2 ||
        cp == 0x1680 || cp == 0x180e ||
        (cp >= 0x2000 && cp <= 0x200f) || (cp >= 0x2028 && cp <= 0x202f) ||
        cp == 0x205f || (cp >= 0x2060 && cp <= 0x2064) ||
        (cp >= 0x2066 && cp <= 0x206f) || cp == 0x3000 || cp == 0xfeff ||
        (cp >= 0xfff9 && cp <= 0xfffb))
        return n;
    return 0;
}

/* Quote and explicitly mark custom station text that spreadsheets may evaluate. */
static int csv_station(FILE *f, const char *name, const char *code) {
    if (!name) return csv_field(f, code);
    const unsigned char *p = (const unsigned char *)name;
    size_t n;
    int leading_separator = 0;
    while ((n = station_ignorable(p)) != 0) {
        if (*p == '\t' || *p == '\r' || *p == '\n')
            leading_separator = 1;
        p += n;
    }
    /* Some spreadsheet locales treat full-width punctuation equivalently. */
    int full_width = strncmp((const char *)p, "\xef\xbc", 2) == 0 &&
                     memchr("\x8b\x8d\x9d\xa0", p[2], 4) != NULL;
    int text_prefix = leading_separator || full_width || (*p && strchr("=+-@", *p) != NULL);
    return csv_field_prefixed(f, name, text_prefix);
}

static int csv_sep(FILE *f) { return fputc(',', f) == EOF ? -1 : 0; }
static int csv_eol(FILE *f) { return fputc('\n', f) == EOF ? -1 : 0; }

static int emit_row(FILE *f, const SqsCard *card, const SqfHistory *h, const SqfStation *stations,
                    size_t n_stations, const SqsCsvOpts *opts, int index) {
    char idm[20] = "", pmm[20] = "", date[16] = "", tm[16] = "", enc[8] = "", exc[8] = "", sys[8];
    snprintf(sys, sizeof sys, "%04x", card->system_code);
    if (opts && opts->include_idm) {
        hex8(card->idm, idm);
        hex8(card->pmm, pmm);
    }
    if (h) {
        date_of(h, date, sizeof date);
        if (h->hour >= 0) snprintf(tm, sizeof tm, "%02d:%02d", h->hour, h->minute);
        code_of(h->has_enter, h->enter_line, h->enter_station, enc, sizeof enc);
        code_of(h->has_exit, h->exit_line, h->exit_station, exc, sizeof exc);
    }
    const char *ens = h ? station_name(stations, n_stations, h, 0) : NULL;
    const char *exs = h ? station_name(stations, n_stations, h, 1) : NULL;
    const char *label = (h && card->brand == SQS_SUICA) ? sqf_suica_process_label(h->process) : NULL;
    char idx[16], fare[24], bal[24], cbal[24];
    if (index > 0) snprintf(idx, sizeof idx, "%d", index);
    else idx[0] = 0;
    if (h) {
        snprintf(fare, sizeof fare, "%d", (int)h->fare_yen);
        snprintf(bal, sizeof bal, "%d", (int)h->balance_yen);
    } else {
        fare[0] = bal[0] = 0;
    }
    if (card->balance_yen >= 0) snprintf(cbal, sizeof cbal, "%d", (int)card->balance_yen);
    else cbal[0] = 0;

    if (csv_field(f, idx)) return -1;
    if (csv_sep(f) || csv_field(f, sqs_brand_id(card->brand))) return -1;
    if (csv_sep(f) || csv_field(f, sys)) return -1;
    if (opts && opts->include_idm) {
        if (csv_sep(f) || csv_field(f, idm)) return -1;
        if (csv_sep(f) || csv_field(f, pmm)) return -1;
    }
    if (csv_sep(f) || csv_field(f, cbal)) return -1;
    if (csv_sep(f) || csv_field(f, date)) return -1;
    if (csv_sep(f) || csv_field(f, tm)) return -1;
    if (csv_sep(f) || csv_field(f, h ? sqf_kind_name(h->kind) : "")) return -1;
    if (csv_sep(f) || csv_field(f, fare)) return -1;
    if (csv_sep(f) || csv_field(f, bal)) return -1;
    if (csv_sep(f) || csv_station(f, ens, enc)) return -1;
    if (csv_sep(f) || csv_station(f, exs, exc)) return -1;
    if (csv_sep(f) || csv_field(f, enc)) return -1;
    if (csv_sep(f) || csv_field(f, exc)) return -1;
    if (csv_sep(f) || csv_field(f, label ? label : "")) return -1;
    return csv_eol(f);
}

int sqs_csv_write(FILE *f, const SqsCard *card, const SqfStation *stations, size_t n_stations,
                  const SqsCsvOpts *opts) {
    SqsCsvOpts def = {0};
    if (!opts) opts = &def;
    if (!f || !card) return -1;

    /* Header */
    if (fputs("index,brand,system_code", f) < 0) return -1;
    if (opts->include_idm && fputs(",idm,pmm", f) < 0) return -1;
    if (fputs(",card_balance_yen,date,time,kind,fare_yen,balance_yen,"
              "enter_station,exit_station,enter_code,exit_code,process_label\n",
              f) < 0)
        return -1;

    if (!card->n_history) return emit_row(f, card, NULL, stations, n_stations, opts, 0);

    for (size_t i = 0; i < card->n_history; i++) {
        if (emit_row(f, card, &card->history[i], stations, n_stations, opts, (int)i + 1) != 0) return -1;
    }
    return 0;
}
