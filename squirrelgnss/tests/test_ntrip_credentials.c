#include "sqntrip_credentials.h"

#include <string.h>

static int check(const char *label, const char *input, size_t length,
                 const char *user, const char *password) {
    const char *path = "build/test-ntrip-stdin.tmp";
    FILE *stream = fopen(path, "w+b");
    if (!stream) return 1;
    int failed = fwrite(input, 1, length, stream) != length ||
                 fseek(stream, 0, SEEK_SET) != 0;
    if (!failed) {
        SqntRequest request = {0};
        int rc = sqnt_read_credentials(stream, &request);
        if (user)
            failed = rc != 0 || strcmp(request.user, user) || strcmp(request.password, password);
        else
            failed = rc == 0 || request.user[0] || request.password[0];
    }
    fclose(stream);
    remove(path);
    if (failed) fprintf(stderr, "failed: %s\n", label);
    return failed;
}

int main(void) {
    int failed = 0;
#define CHECK(label, input, user, pass) failed |= check(label, input, sizeof(input) - 1, user, pass)
    CHECK("LF", "fixture-user\nfixture-token\n", "fixture-user", "fixture-token");
    CHECK("CRLF and empty password", "fixture-user\r\n\r\n", "fixture-user", "");
    CHECK("missing password line", "fixture-user\n", NULL, NULL);
    CHECK("empty username", "\nfixture-token\n", NULL, NULL);
    CHECK("embedded null", "fixture-user\nfake\0token\n", NULL, NULL);
    CHECK("last line without newline", "fixture-user\nfixture-token", "fixture-user", "fixture-token");
#undef CHECK
    char oversized[SQNT_MAX_USER + 5];
    memset(oversized, 'x', SQNT_MAX_USER);
    memcpy(oversized + SQNT_MAX_USER, "\ntest", 5);
    failed |= check("overlong username", oversized, sizeof oversized, NULL, NULL);
    if (!failed) puts("ntrip credential input tests ok");
    return failed != 0;
}
