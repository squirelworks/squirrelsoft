#include "sqntrip_credentials.h"

#include <string.h>

static int read_line(FILE *input, char *out, size_t cap) {
    size_t len = 0;
    int ch;
    while ((ch = fgetc(input)) != EOF && ch != '\n') {
        if (ch == '\r') {
            ch = fgetc(input);
            if (ch != '\n') return -1;
            break;
        }
        if (ch == 0 || len == cap - 1) return -1;
        out[len++] = (char)ch;
    }
    if (ferror(input) || (ch == EOF && !len)) return -1;
    out[len] = 0;
    return 0;
}

int sqnt_read_credentials(FILE *input, SqntRequest *req) {
    if (read_line(input, req->user, sizeof req->user) || !req->user[0] ||
        read_line(input, req->password, sizeof req->password)) {
        memset(req->user, 0, sizeof req->user);
        memset(req->password, 0, sizeof req->password);
        return -1;
    }
    return 0;
}
