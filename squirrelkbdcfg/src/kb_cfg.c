#include "kb_cfg.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <process.h>
#include <sys/stat.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

int kb_cfg_from_iface(const KbIface *k, KbCfg *cfg)
{
    if (!k || !cfg)
        return -1;
    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->magic, sizeof(cfg->magic), "%s", KB_CFG_MAGIC);
    snprintf(cfg->layout, sizeof(cfg->layout), "%s", k->layout);
    cfg->rows = k->rows;
    cfg->cols = k->cols;
    cfg->debounce_ms = k->debounce_ms;
    cfg->scan_hz = k->scan_hz;
    cfg->nkeys = k->nkeys;
    memcpy(cfg->keys, k->keys, sizeof(KbKey) * (size_t)k->nkeys);
    return 0;
}

int kb_cfg_write(const char *path, const KbCfg *cfg)
{
    if (!path || !*path || !cfg)
        return -1;

    size_t capacity = strlen(path) + 48;
    char *temporary = malloc(capacity);
    if (!temporary)
        return -1;
#ifdef _WIN32
    long pid = _getpid();
#else
    long pid = (long)getpid();
#endif
    int fd = -1;
    /* Exclusive creation avoids truncating another writer's temporary file. */
    for (int attempt = 0; attempt < 100; attempt++) {
        snprintf(temporary, capacity, "%s.tmp.%ld.%d", path, pid, attempt);
#ifdef _WIN32
        fd = _open(temporary, _O_WRONLY | _O_CREAT | _O_EXCL | _O_TEXT,
                   _S_IREAD | _S_IWRITE);
#else
        fd = open(temporary, O_WRONLY | O_CREAT | O_EXCL, 0600);
#endif
        if (fd >= 0 || errno != EEXIST)
            break;
    }
    if (fd < 0) {
        free(temporary);
        return -1;
    }
#ifdef _WIN32
    FILE *f = _fdopen(fd, "w");
    if (!f)
        _close(fd);
#else
    FILE *f = fdopen(fd, "w");
    if (!f)
        close(fd);
#endif
    if (!f) {
        remove(temporary);
        free(temporary);
        return -1;
    }

    fprintf(f, "%s\n", KB_CFG_MAGIC);
    fprintf(f, "layout: %s\n", cfg->layout);
    fprintf(f, "rows: %d\n", cfg->rows);
    fprintf(f, "cols: %d\n", cfg->cols);
    fprintf(f, "debounce_ms: %d\n", cfg->debounce_ms);
    fprintf(f, "scan_hz: %d\n", cfg->scan_hz);
    for (int i = 0; i < cfg->nkeys; i++)
        fprintf(f, "key %s: %d %d\n", cfg->keys[i].name, cfg->keys[i].row,
                cfg->keys[i].col);
    int failed = ferror(f);
    if (fclose(f) != 0)
        failed = 1;
    if (!failed) {
#ifdef _WIN32
        failed = !MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING);
#else
        failed = rename(temporary, path) != 0;
#endif
    }
    if (failed)
        remove(temporary);
    free(temporary);
    return failed ? -1 : 0;
}

int kb_cfg_read(const char *path, KbCfg *cfg, char *err, int errlen)
{
    KbIface tmp;
    if (kb_iface_load(path, &tmp, err, errlen) != 0)
        return -1;
    /* magic line optional — iface loader skips unknown; require SQKB1 first line */
    {
        FILE *f = fopen(path, "r");
        char line[64];
        if (!f)
            return -1;
        if (!fgets(line, sizeof(line), f) || strncmp(line, KB_CFG_MAGIC, 5) != 0) {
            fclose(f);
            if (err && errlen > 0)
                snprintf(err, errlen, "bad magic");
            return -1;
        }
        fclose(f);
    }
    return kb_cfg_from_iface(&tmp, cfg);
}

int kb_cfg_matches_iface(const KbCfg *cfg, const KbIface *k)
{
    int i;
    if (!cfg || !k)
        return 0;
    if (cfg->rows != k->rows || cfg->cols != k->cols || cfg->nkeys != k->nkeys)
        return 0;
    if (strcmp(cfg->layout, k->layout) != 0)
        return 0;
    for (i = 0; i < k->nkeys; i++) {
        if (strcmp(cfg->keys[i].name, k->keys[i].name) != 0)
            return 0;
        if (cfg->keys[i].row != k->keys[i].row || cfg->keys[i].col != k->keys[i].col)
            return 0;
    }
    return 1;
}
