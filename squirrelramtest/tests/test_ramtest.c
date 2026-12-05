#include "rm_iface.h"
#include "rm_live.h"
#include "rm_report.h"
#include "rm_selftest.h"
#include "rm_spd.h"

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

static void fixture_spd_validation(void)
{
    RmIface m;
    char err[RM_MSG_LEN];
    const char header[] = "ISM-MEM memory interface 1\nspd: ";
    char full[sizeof(header) + 3 * (RM_SPD_MAX + 1)];
    memcpy(full, header, sizeof(header) - 1);
    char *next = full + sizeof(header) - 1;
    for (int i = 0; i < RM_SPD_MAX; i++, next += 3)
        memcpy(next, "00 ", 3);
    *next = 0;
    expect(rm_iface_parse(&m, full, err, sizeof(err)) == 0 &&
               m.spd_len == RM_SPD_MAX && rm_spd_checksum_ok(&m),
           "complete maximum-size SPD without explicit byte count");
    memcpy(next, "00", 3);
    expect(rm_iface_parse(&m, full, err, sizeof(err)) != 0, "SPD above byte capacity");
    expect(rm_iface_parse(&m, "ISM-MEM memory interface 1\nspd: 100 00\n",
                          err, sizeof(err)) != 0, "SPD byte above ff");
    expect(rm_iface_parse(&m, "ISM-MEM memory interface 1\nspd: 00+00\n",
                          err, sizeof(err)) != 0, "SPD entries require spacing");
    expect(rm_iface_parse(&m, "ISM-MEM memory interface 1\nspd_bytes: 3\nspd: 00 00\n",
                          err, sizeof(err)) != 0, "mismatched SPD declaration before data");
    expect(rm_iface_parse(&m, "ISM-MEM memory interface 1\nspd: 00 00\nspd_bytes: 3\n",
                          err, sizeof(err)) != 0, "mismatched SPD declaration after data");
    expect(rm_iface_parse(&m, "ISM-MEM memory interface 1\nspd: aa aa\nspd_bytes: 2\n",
                          err, sizeof(err)) == 0 && m.spd_len == 2 && rm_spd_checksum_ok(&m),
           "matching SPD declaration after data");
}

int main(void)
{
    RmIface m;
    RmTestResult res;
    char err[RM_MSG_LEN];
    char buf[1024];
    char line[256];
    FILE *f;
    const char *iface = "fixtures/memory/interface.ismem";

    fails = 0;
    /* build/ is created by the Makefile before this test runs (Windows
     * mkdir takes one arg only; do not call POSIX mkdir(path, mode)). */

    fixture_spd_validation();
    expect(rm_iface_load(iface, &m, err, (int)sizeof(err)) == 0, "load iface");
    expect(strcmp(m.part, "LY68L6400SLIT") == 0, "part");
    expect(m.spd_i2c_addr == 0x50, "spd addr");
    expect(m.spd_len == 16, "spd len");
    expect(rm_spd_checksum_ok(&m), "spd xor");
    expect(rm_spd_print(&m, buf, (int)sizeof(buf)) == 0, "spd print");
    expect(strstr(buf, "xor=ok") != NULL, "print xor ok");

    expect(rm_selftest_run(&m, &res) == 0, "selftest run");
    expect(res.ok, "selftest pass");
    expect(res.npass > 0, "npass");
    expect(res.nfail == 0, "nfail");
    expect(strstr(res.summary, "PASS") != NULL, "summary PASS");

    expect(rm_report_write("build/test-ramtest-report.txt", &m, &res) == 0,
           "report write");
    f = fopen("build/test-ramtest-report.txt", "rb");
    expect(f != NULL, "report open");
    if (f) {
        expect(fgets(line, (int)sizeof(line), f) != NULL, "report header");
        expect(strstr(line, "SquirrelRamTest report") != NULL, "report magic");
        expect(fgets(line, (int)sizeof(line), f) != NULL, "result line");
        expect(strstr(line, "PASS") != NULL, "result PASS");
        fclose(f);
    }

    /* Soft #203: USB-CDC ISM SPD: framing from live-stub */
    expect(rm_iface_load(iface, &m, err, (int)sizeof(err)) == 0, "reload");
    expect(rm_spd_apply_cdc_path(&m, "fixtures/memory/cdc-spd-stub.sqspd", err,
                                 (int)sizeof(err)) == 0,
           "cdc stub");
    expect(m.spd_len == 16 && rm_spd_checksum_ok(&m), "cdc xor");
    expect(rm_selftest_run(&m, &res) == 0 && res.ok, "cdc selftest");

    /* Soft #204: Soft host Soft-driven live march */
    {
        RmLive live;
        expect(rm_live_open(&live, "stub", m.pattern_bytes, err,
                            (int)sizeof(err)) == 0,
               "live open");
        expect(rm_live_march(&live, &m, &res) == 0 && res.ok, "live march");
        expect(strstr(res.summary, "live march") != NULL, "live summary");
        rm_live_close(&live);
        expect(rm_live_open(&live, "/dev/ttyACM0", 4096, err,
                            (int)sizeof(err)) == -1,
               "acm refuse");
    }

    /* Bad SPD xor must fail. */
    m.spd[m.spd_len - 1] ^= 0xffu;
    expect(!rm_spd_checksum_ok(&m), "bad xor detected");
    expect(rm_selftest_run(&m, &res) == 0, "selftest bad spd");
    expect(!res.ok, "selftest fail on bad spd");
    expect(strstr(res.summary, "FAIL") != NULL, "summary FAIL");

    if (fails) {
        fprintf(stderr, "%d failure(s)\n", fails);
        return 1;
    }
    printf("test_ramtest ok\n");
    return 0;
}
