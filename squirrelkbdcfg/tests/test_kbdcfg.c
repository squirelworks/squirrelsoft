#include "kb_cfg.h"
#include "kb_iface.h"
#include "kb_layout.h"

#include <stdio.h>
#include <string.h>

static int fails;

static void expect(int cond, const char *msg)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        fails++;
    }
}

static void check_fixture_cells(const char *keys, const char *expected_error)
{
    const char *path = "build/test-matrix.ismhid";
    KbIface k;
    char err[KB_MSG_LEN] = "";
    FILE *f = fopen(path, "w");
    expect(f != NULL, "create matrix fixture");
    if (!f)
        return;
    fprintf(f, "ISM-HID keyboard interface 1\nlayout: small\n%srows: 2\ncols: 3\n", keys);
    if (fclose(f) != 0) {
        expect(0, "write matrix fixture");
        return;
    }
    int rc = kb_iface_load(path, &k, err, sizeof(err));
    if (expected_error)
        expect(rc != 0 && strstr(err, expected_error) != NULL, expected_error);
    else
        expect(rc == 0 && k.nkeys == 2, "distinct matrix cells within bounds");
    remove(path);
}

int main(void)
{
    KbIface k;
    KbCfg cfg, cfg2;
    char err[KB_MSG_LEN];
    char buf[2048];
    const char *iface = "fixtures/keyboard-60/interface.ismhid";

    fails = 0;
    expect(kb_iface_load(iface, &k, err, sizeof(err)) == 0, "load iface");
    expect(k.rows == 5 && k.cols == 14, "geometry");
    expect(k.nkeys >= 5, "keys present");
    expect(kb_layout_at(&k, 0, 0) && strcmp(kb_layout_at(&k, 0, 0), "ESC") == 0,
           "ESC at 0,0");
    expect(kb_layout_print(&k, buf, sizeof(buf)) == 0, "print");
    expect(strstr(buf, "ESC") != NULL, "print has ESC");

    expect(kb_cfg_from_iface(&k, &cfg) == 0, "cfg from iface");
    expect(kb_cfg_write("build/test.sqkb", &cfg) == 0, "cfg write");
    expect(kb_cfg_read("build/test.sqkb", &cfg2, err, sizeof(err)) == 0, "cfg read");
    expect(kb_cfg_matches_iface(&cfg2, &k), "round-trip");

    check_fixture_cells("key A: 0 0\nkey B: 1 2\n", NULL);
    check_fixture_cells("key A: 0 0\nkey B: 0 0\n", "keys A and B share matrix cell 0,0");
    check_fixture_cells("key A: -1 2\n", "key A: cell -1,2 outside");
    check_fixture_cells("key A: 0 -1\n", "key A: cell 0,-1 outside");
    check_fixture_cells("key A: 2 2\n", "key A: cell 2,2 outside");
    check_fixture_cells("key A: 1 3\n", "key A: cell 1,3 outside");

    if (fails) {
        fprintf(stderr, "%d failure(s)\n", fails);
        return 1;
    }
    printf("test_kbdcfg ok\n");
    return 0;
}
