#include "ms_btn.h"
#include "ms_cfg.h"
#include "ms_dpi.h"
#include "ms_iface.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *default_iface(void)
{
    return "fixtures/mouse/interface.ismhid";
}

static int load_iface(const char *path, MsIface *m)
{
    char err[MS_MSG_LEN];
    if (ms_iface_load(path, m, err, sizeof(err)) != 0) {
        fprintf(stderr, "load: %s\n", err);
        return 1;
    }
    return 0;
}

static int cmd_show(const char *iface_path)
{
    MsIface m;
    char dpi[512], btn[512];
    if (load_iface(iface_path, &m) != 0)
        return 1;
    if (ms_dpi_print(&m, dpi, sizeof(dpi)) != 0 || ms_btn_print(&m, btn, sizeof(btn)) != 0)
        return 1;
    fputs(dpi, stdout);
    fputs(btn, stdout);
    return 0;
}

static int cmd_roundtrip(MsIface *m, const char *cfg_path)
{
    MsCfg cfg, cfg2;
    char err[MS_MSG_LEN];
    if (ms_cfg_from_iface(m, &cfg) != 0 || ms_cfg_write(cfg_path, &cfg) != 0) {
        fprintf(stderr, "cfg-write failed\n");
        return 1;
    }
    if (ms_cfg_read(cfg_path, &cfg2, err, sizeof(err)) != 0) {
        fprintf(stderr, "cfg-read: %s\n", err);
        return 1;
    }
    if (!ms_cfg_matches_iface(&cfg2, m)) {
        fprintf(stderr, "round-trip mismatch\n");
        return 1;
    }
    printf("cfg round-trip ok (dpi=%d buttons=%d)\n", cfg2.active_dpi, cfg2.nmap);
    return 0;
}

static int edit_options(int argc, char **argv, const char **iface, const char **out)
{
    int has_iface = 0;
    for (int i = 0; i + 1 < argc; i += 2) {
        if (strcmp(argv[i], "--iface") == 0 && !has_iface) {
            *iface = argv[i + 1];
            has_iface = 1;
        } else if (strcmp(argv[i], "--out") == 0 && !*out) {
            *out = argv[i + 1];
        } else {
            return -1;
        }
    }
    return argc % 2 == 0 ? 0 : -1;
}

static int export_edit(const MsIface *m, const char *out)
{
    MsCfg cfg;
    if (!out)
        return 0;
    if (ms_cfg_from_iface(m, &cfg) != 0 || ms_cfg_create(out, &cfg) != 0) {
        fprintf(stderr, "cannot create config: %s\n", out);
        return 1;
    }
    return 0;
}

static int config_name(const char *name)
{
    size_t len = strlen(name);
    return len > 0 && len < MS_NAME_LEN && !isspace((unsigned char)name[0]) &&
           !isspace((unsigned char)name[len - 1]) && !strpbrk(name, "\r\n");
}

int main(int argc, char **argv)
{
    const char *iface = default_iface();
    if (argc < 2) {
        fprintf(stderr,
                "usage: %s show|dpi-set|button-map|cfg-write|cfg-read|demo ...\n",
                argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "show") == 0) {
        if (argc >= 4 && strcmp(argv[2], "--iface") == 0)
            iface = argv[3];
        return cmd_show(iface);
    }
    if (strcmp(argv[1], "dpi-set") == 0) {
        MsIface m;
        const char *out = NULL;
        if (argc < 3 || edit_options(argc - 3, argv + 3, &iface, &out) != 0) {
            fprintf(stderr, "usage: %s dpi-set CPI [--iface FILE] [--out NEW_FILE]\n", argv[0]);
            return 2;
        }
        char *end;
        errno = 0;
        long cpi = strtol(argv[2], &end, 10);
        if (errno || end == argv[2] || *end || cpi <= 0 || cpi > INT_MAX) {
            fprintf(stderr, "dpi-set requires a positive integer CPI\n");
            return 2;
        }
        if (load_iface(iface, &m) != 0)
            return 1;
        if (ms_dpi_set(&m, (int)cpi) != 0) {
            fprintf(stderr, "dpi-set failed\n");
            return 1;
        }
        if (export_edit(&m, out) != 0)
            return 1;
        printf("active_dpi=%d steps=%d\n", m.active_dpi, m.ndpi);
        return 0;
    }
    if (strcmp(argv[1], "button-map") == 0) {
        MsIface m;
        const char *out = NULL;
        if (argc < 4 || edit_options(argc - 4, argv + 4, &iface, &out) != 0) {
            fprintf(stderr, "usage: %s button-map PHYS ACT [--iface FILE] [--out NEW_FILE]\n", argv[0]);
            return 2;
        }
        if (!config_name(argv[2]) || strchr(argv[2], ':') || !config_name(argv[3])) {
            fprintf(stderr, "invalid button or action name\n");
            return 2;
        }
        if (load_iface(iface, &m) != 0)
            return 1;
        if (ms_btn_remap(&m, argv[2], argv[3]) != 0) {
            fprintf(stderr, "button-map failed\n");
            return 1;
        }
        if (export_edit(&m, out) != 0)
            return 1;
        printf("%s -> %s\n", argv[2], argv[3]);
        return 0;
    }
    if (strcmp(argv[1], "cfg-write") == 0) {
        MsIface m;
        MsCfg cfg;
        const char *out = argc >= 3 ? argv[2] : "build/out.sqms";
        if (argc >= 5 && strcmp(argv[2], "--iface") == 0) {
            iface = argv[3];
            out = argv[4];
        }
        if (load_iface(iface, &m) != 0)
            return 1;
        if (ms_cfg_from_iface(&m, &cfg) != 0 || ms_cfg_write(out, &cfg) != 0)
            return 1;
        printf("wrote %s\n", out);
        return 0;
    }
    if (strcmp(argv[1], "cfg-read") == 0) {
        MsCfg cfg;
        char err[MS_MSG_LEN];
        const char *in = argc >= 3 ? argv[2] : "build/out.sqms";
        if (ms_cfg_read(in, &cfg, err, sizeof(err)) != 0) {
            fprintf(stderr, "cfg-read: %s\n", err);
            return 1;
        }
        printf("read %s dpi=%d buttons=%d profile=%s\n", in, cfg.active_dpi, cfg.nmap,
               cfg.dpi_profile);
        return 0;
    }
    if (strcmp(argv[1], "demo") == 0) {
        MsIface m;
        if (cmd_show(iface) != 0)
            return 1;
        if (load_iface(iface, &m) != 0)
            return 1;
        if (ms_dpi_set(&m, 1600) != 0 || ms_btn_remap(&m, "side1", "forward") != 0) {
            fprintf(stderr, "demo edit failed\n");
            return 1;
        }
        printf("demo edit active_dpi=%d side1=%s\n", m.active_dpi, ms_btn_action(&m, "side1"));
        return cmd_roundtrip(&m, "build/demo.sqms");
    }
    fprintf(stderr, "unknown command\n");
    return 2;
}
