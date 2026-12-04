/* SquirrelPaint: a paint program on libs/sqgui. Original code. */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "paintgui.h"
#include "paintio.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#include <process.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

static void usage(FILE *f) {
    fputs("usage: squirrelpaint [options] [FILE]\n"
          "  FILE, --open FILE  open a PNG, BMP or PPM (PGM too)\n"
          "  --new WxH        start with a white picture (640x480 unless one is opened)\n"
          "  --do CMD         draw: \"color ff0000\", \"size 6\", \"line 10 10 200 80\",\n"
          "                   \"rect 20 20 120 90 square\", \"fill on\", \"ellipse ...\",\n"
          "                   \"brush X Y X Y ...\", \"fill X Y\", \"pick X Y\", \"undo\",\n"
          "                   \"select 0 0 99 99\", \"copy\", \"paste 10 10\", \"rotate 90\",\n"
          "                   \"flip h\", \"resize 320 240 smooth\", \"crop\", \"canvas W H\",\n"
          "                   \"text 10 10 Hello\", \"polygon 0 0 50 0 25 40\",\n"
          "                   \"curve 0 0 99 0 50 60\", \"spray 40 40\"\n"
          "  --script FILE    the same, one command a line (# for comments)\n"
          "  --save FILE      write the picture (.png, .bmp, or .ppm / .pnm) after the commands\n"
          "  --snapshot FILE  draw one 960x680 frame of the window to FILE (PPM), no window\n"
          "  --gui-frames N   close the window after N frames (testing)\n"
          "  --help           this text\n",
          f);
}

static PaintDoc doc;      /* about 30 MB: the picture, the press copy, undo and fill */
static PaintGui gui;
static uint8_t file_buf[16 << 20];
static uint32_t file_px[PAINT_MAX_W * PAINT_MAX_H];

static int open_file(PaintGui *g, const char *path, char *msg, size_t cap) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(msg, cap, "cannot read it");
        return -1;
    }
    size_t n = fread(file_buf, 1, sizeof file_buf, f);
    int big = n == sizeof file_buf && fgetc(f) != EOF;
    fclose(f);
    if (big) {
        snprintf(msg, cap, "too big a file");
        return -1;
    }
    int w, h;
    if (paint_read_image(file_buf, n, file_px, sizeof file_px / sizeof file_px[0], &w, &h, msg, cap)) return -1;
    if (w > PAINT_MAX_W || h > PAINT_MAX_H || paint_load(g->doc, file_px, w, h)) {
        snprintf(msg, cap, "%d x %d is bigger than %d x %d", w, h, PAINT_MAX_W, PAINT_MAX_H);
        return -1;
    }
    snprintf(g->path, sizeof g->path, "%s", path);
    return 0;
}

#ifndef _WIN32
/* Follow the final component even if its target does not exist yet. Relative
 * targets are interpreted from the directory that contains each link. */
static char *save_target(const char *path) {
    char *target = strdup(path);
    for (int links = 0; target; links++) {
        struct stat entry;
        if (lstat(target, &entry) != 0) {
            if (errno == ENOENT) return target;
            break;
        }
        if (!S_ISLNK(entry.st_mode)) return target;
        if (links == 40) break;

        const char *slash = strrchr(target, '/');
        size_t prefix = slash ? (size_t)(slash - target + 1) : 0;
        size_t room = 256;
        char *next = NULL;
        for (;;) {
            next = malloc(prefix + room + 1);
            if (!next) break;
            ssize_t n = readlink(target, next + prefix, room);
            if (n >= 0 && (size_t)n < room) {
                next[prefix + (size_t)n] = '\0';
                if (next[prefix] == '/')
                    memmove(next, next + prefix, (size_t)n + 1);
                else
                    memcpy(next, target, prefix);
                break;
            }
            free(next);
            next = NULL;
            if (n < 0 || room > (SIZE_MAX - prefix - 1) / 2) break;
            room *= 2;
        }
        free(target);
        target = next;
    }
    free(target);
    return NULL;
}
#endif

/* A sibling temporary file makes the final replacement a same-directory move. */
static int save_image(const char *path, size_t n, char *msg, size_t cap) {
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
    long pid = _getpid();
#else
    long pid = (long)getpid();
    struct stat old_image;
    mode_t mode = 0666;
    if (stat(path, &old_image) == 0) {
        /* A writable directory alone can permit rename over a read-only file. */
        if (faccessat(AT_FDCWD, path, W_OK, AT_EACCESS) != 0) {
            snprintf(msg, cap, "cannot write the destination image");
            return -1;
        }
        mode = old_image.st_mode & 0666;
    } else if (errno != ENOENT) {
        snprintf(msg, cap, "cannot access the destination image");
        return -1;
    }
#endif
    size_t prefix = slash ? (size_t)(slash - path + 1) : 0;
#ifdef _WIN32
    if (!prefix && path[0] && path[1] == ':') prefix = 2;
#endif
    char *temporary = malloc(prefix + 64);
    if (!temporary) {
        snprintf(msg, cap, "cannot create a temporary image");
        return -1;
    }
    memcpy(temporary, path, prefix);
    int fd = -1;
    for (int attempt = 0; attempt < 100; attempt++) {
        snprintf(temporary + prefix, 64, ".sqpaint-%ld-%d.tmp", pid, attempt);
#ifdef _WIN32
        fd = _open(temporary, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY,
                   _S_IREAD | _S_IWRITE);
#else
        fd = open(temporary, O_WRONLY | O_CREAT | O_EXCL, mode);
#endif
        if (fd >= 0 || errno != EEXIST) break;
    }
    if (fd < 0) {
        snprintf(msg, cap, "cannot create a temporary image");
        free(temporary);
        return -1;
    }
#ifdef _WIN32
    FILE *f = _fdopen(fd, "wb");
    if (!f) _close(fd);
#else
    FILE *f = fdopen(fd, "wb");
    if (!f) close(fd);
#endif
    int ok = f && fwrite(file_buf, 1, n, f) == n;
    if (f && fclose(f) != 0) ok = 0;
    if (!ok) {
        snprintf(msg, cap, "could not write all of it");
    } else {
#ifdef _WIN32
        ok = MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING) != 0;
#else
        ok = rename(temporary, path) == 0;
#endif
        if (!ok) snprintf(msg, cap, "cannot replace the destination image");
    }
    if (!ok) remove(temporary);
    free(temporary);
    return ok ? 0 : -1;
}

static int save_file(PaintGui *g, const char *path, char *msg, size_t cap) {
    PaintDoc *d = g->doc;
    paint_finish(d); /* a polygon, curve or text under way goes in, */
    paint_drop(d);   /* and a pasted or moved selection still floating */
    size_t n = paint_write_image(paint_kind_of_name(path), d->px, d->w, d->h, file_buf, sizeof file_buf);
    if (!n || n > sizeof file_buf) {
        snprintf(msg, cap, "too big to write");
        return -1;
    }
#ifdef _WIN32
    if (save_image(path, n, msg, cap)) return -1;
#else
    char *target = save_target(path);
    if (!target) {
        snprintf(msg, cap, "cannot resolve the destination image");
        return -1;
    }
    int result = save_image(target, n, msg, cap);
    free(target);
    if (result) return -1;
#endif
    if (path != g->path) snprintf(g->path, sizeof g->path, "%s", path);
    return 0;
}

static int run_command(const char *where, const char *cmd) {
    char msg[120];
    if (paint_command(&doc, cmd, msg, sizeof msg)) {
        fprintf(stderr, "squirrelpaint: %s%s: %s\n", where, cmd, msg);
        return -1;
    }
    return 0;
}

static int run_script(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "squirrelpaint: cannot read %s\n", path);
        return -1;
    }
    char line[1024], where[300];
    int no = 0, rc = 0;
    while (fgets(line, sizeof line, f)) {
        no++;
        line[strcspn(line, "\r\n")] = 0;
        const char *p = line + strspn(line, " \t");
        if (!*p || *p == '#') continue;
        snprintf(where, sizeof where, "%.200s:%d: ", path, no);
        if (run_command(where, p)) {
            rc = -1;
            break;
        }
    }
    fclose(f);
    return rc;
}

int main(int argc, char **argv) {
    const char *open = NULL, *save = NULL, *snapshot = NULL;
    int nw = 640, nh = 480, sized = 0, frames = 0;
    /* first the picture: --new or a file */
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        int more = i + 1 < argc;
        if (!strcmp(a, "--help") || !strcmp(a, "-h")) {
            usage(stdout);
            return 0;
        } else if (!strcmp(a, "--new") && more) {
            char x;
            if (sscanf(argv[++i], "%d%c%d", &nw, &x, &nh) != 3 || (x != 'x' && x != 'X')) {
                fprintf(stderr, "squirrelpaint: --new %s: expected WxH, as in 640x480\n", argv[i]);
                return 2;
            }
            sized = 1;
        } else if (!strcmp(a, "--open") && more) {
            open = argv[++i];
        } else if ((!strcmp(a, "--do") || !strcmp(a, "--script") || !strcmp(a, "--save") ||
                    !strcmp(a, "--snapshot") || !strcmp(a, "--gui-frames")) &&
                   more) {
            i++;
        } else if (a[0] != '-' && !open) {
            open = a;
        } else {
            usage(stderr);
            return 2;
        }
    }
    if (paint_new(&doc, nw, nh)) {
        fprintf(stderr, "squirrelpaint: a picture is 1x1 to %dx%d\n", PAINT_MAX_W, PAINT_MAX_H);
        return 2;
    }
    paint_gui_init(&gui, &doc);
    gui.open_file = open_file;
    gui.save_file = save_file;
    if (open && !sized) {
        char msg[120];
        if (open_file(&gui, open, msg, sizeof msg)) {
            fprintf(stderr, "squirrelpaint: %s: %s\n", open, msg);
            return 1;
        }
    } else if (open) {
        snprintf(gui.path, sizeof gui.path, "%s", open); /* a new picture, to be saved there */
    }
    /* then the drawing, in order */
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--new") || !strcmp(a, "--open")) {
            i++;
        } else if (!strcmp(a, "--do")) {
            if (run_command("", argv[++i])) return 1;
        } else if (!strcmp(a, "--script")) {
            if (run_script(argv[++i])) return 1;
        } else if (!strcmp(a, "--save")) {
            save = argv[++i];
        } else if (!strcmp(a, "--snapshot")) {
            snapshot = argv[++i];
        } else if (!strcmp(a, "--gui-frames")) {
            frames = atoi(argv[++i]);
        }
    }
    if (save) {
        char msg[120];
        if (save_file(&gui, save, msg, sizeof msg)) {
            fprintf(stderr, "squirrelpaint: %s: %s\n", save, msg);
            return 1;
        }
        doc.changed = 0;
    }
    if (snapshot) {
        enum { W = 960, H = 680 };
        static uint32_t px[W * H];
        sqg_canvas cv;
        sqg_canvas_init(&cv, px, W, H, W);
        sqg_ui ui;
        sqg_ui_init(&ui, NULL, 1);
        sqg_input in = {0};
        in.mx = in.my = -1;
        sqg_begin(&ui, &cv, &in);
        paint_gui_frame(&gui, &ui);
        sqg_end(&ui);
        if (sqg_write_ppm(&cv, snapshot)) {
            fprintf(stderr, "squirrelpaint: could not write %s\n", snapshot);
            return 1;
        }
        printf("%d x %d\n", doc.w, doc.h);
        return 0;
    }
    if (save) return 0; /* drawn and saved: no window wanted */
    return paint_gui_run(&gui, frames);
}
