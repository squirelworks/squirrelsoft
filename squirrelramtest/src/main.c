#include "rm_iface.h"
#include "rm_live.h"
#include "rm_report.h"
#include "rm_selftest.h"
#include "rm_spd.h"

#include <stdio.h>
#include <string.h>

static const char *default_iface(void)
{
    return "fixtures/memory/interface.ismem";
}

static int load_iface(const char *path, RmIface *m)
{
    char err[RM_MSG_LEN];
    if (rm_iface_load(path, m, err, (int)sizeof(err)) != 0) {
        fprintf(stderr, "load: %s\n", err);
        return 1;
    }
    return 0;
}

static int apply_cdc(RmIface *m, const char *spd_cdc)
{
    char err[RM_MSG_LEN];
    if (!spd_cdc)
        return 0;
    if (rm_spd_apply_cdc_path(m, spd_cdc, err, (int)sizeof(err)) != 0) {
        fprintf(stderr, "spd-cdc: %s\n", err);
        return 1;
    }
    printf("spd-cdc: applied %d bytes from %s (xor ok)\n", m->spd_len, spd_cdc);
    return 0;
}

static int cmd_show(const char *iface_path, const char *spd_cdc)
{
    RmIface m;
    char buf[1024];
    if (load_iface(iface_path, &m) != 0)
        return 1;
    if (apply_cdc(&m, spd_cdc) != 0)
        return 1;
    if (rm_spd_print(&m, buf, (int)sizeof(buf)) != 0)
        return 1;
    fputs(buf, stdout);
    return 0;
}

static int cmd_selftest(const char *iface_path, const char *report_path,
                        const char *spd_cdc, const char *live_ep)
{
    RmIface m;
    RmTestResult res;
    if (load_iface(iface_path, &m) != 0)
        return 1;
    if (apply_cdc(&m, spd_cdc) != 0)
        return 1;
    if (live_ep) {
        RmLive live;
        char err[RM_MSG_LEN];
        if (rm_live_open(&live, live_ep, m.pattern_bytes, err,
                         (int)sizeof(err)) != 0) {
            fprintf(stderr, "live-march: %s\n", err);
            return 1;
        }
        rm_live_march(&live, &m, &res);
        puts(res.summary);
        rm_live_close(&live);
    } else {
        if (rm_selftest_run(&m, &res) != 0)
            return 1;
        puts(res.summary);
    }
    if (report_path) {
        if (rm_report_write(report_path, &m, &res) != 0) {
            fprintf(stderr, "report write failed\n");
            return 1;
        }
        printf("wrote %s\n", report_path);
    }
    return res.ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    const char *iface = default_iface();
    const char *spd_cdc = NULL;
    const char *live_ep = NULL;
    const char *report = "build/ramtest-report.txt";
    if (argc < 2) {
        fprintf(stderr, "usage: %s show [--iface FILE] [--spd-cdc PATH]\n"
                        "       %s selftest [--iface FILE] [--spd-cdc PATH] "
                        "[--live-march ENDPOINT] [--report FILE]\n"
                        "       %s demo\n", argv[0], argv[0], argv[0]);
        return 2;
    }
    int show = strcmp(argv[1], "show") == 0;
    int selftest = strcmp(argv[1], "selftest") == 0;
    if (show || selftest) {
        int i;
        for (i = 2; i < argc; i++) {
            const char *option = argv[i];
            const char **value;
            if (strcmp(option, "--iface") == 0) {
                value = &iface;
            } else if (strcmp(option, "--spd-cdc") == 0) {
                value = &spd_cdc;
            } else if (selftest && strcmp(option, "--live-march") == 0) {
                value = &live_ep;
            } else if (selftest && strcmp(option, "--report") == 0) {
                value = &report;
            } else {
                fprintf(stderr, "%s: unexpected argument %s\n", argv[1], option);
                return 2;
            }
            if (i + 1 == argc || !argv[i + 1][0] || strncmp(argv[i + 1], "--", 2) == 0) {
                fprintf(stderr, "%s: %s requires a value\n", argv[1], option);
                return 2;
            }
            *value = argv[++i];
        }
        if (show)
            return cmd_show(iface, spd_cdc);
        return cmd_selftest(iface, report, spd_cdc, live_ep);
    }
    if (strcmp(argv[1], "demo") == 0) {
        if (argc != 2) {
            fprintf(stderr, "demo: unexpected argument %s\n", argv[2]);
            return 2;
        }
        if (cmd_show(iface, spd_cdc) != 0)
            return 1;
        return cmd_selftest(iface, "build/demo-ramtest-report.txt", spd_cdc,
                            NULL);
    }
    fprintf(stderr, "unknown command\n");
    return 2;
}
