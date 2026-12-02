#include "sqgui.h"

enum {
    SYS_PUTS = 1, SYS_WINOPEN = 37, SYS_WINCLOSE = 38, SYS_WINDRAW = 41,
    SYS_WINFLUSH = 42, SYS_WINEVENT = 43,
    WD_BLIT = 4, WD_PIXEL = 7,
    WE_KEY = 1, WE_DOWN = 2, WE_CLOSE = 6, WE_PAINT = 8,
    WIDTH = 160, HEIGHT = 72
};

typedef struct {
    int x, y, w, h;
    const char *title;
    int flags;
} WindowOpen;

typedef struct {
    int op, x, y, w, h, colour;
    const unsigned char *pixels;
} WindowDraw;

typedef struct { int type, window, p1, p2; } WindowEvent;

static uint32_t pixels[WIDTH * HEIGHT];
static unsigned char indexed[WIDTH * HEIGHT];

static int win_call(int number, uintptr_t first, uintptr_t second)
{
    __asm__ volatile ("int $0x80" : "+a"(number) : "b"(first), "c"(second) : "memory", "cc");
    return number;
}

/* The OS window manager retains the 64-colour EGA DAC palette. */
static unsigned char ega_index(uint32_t argb)
{
    unsigned int r = ((argb >> 16 & 255) + 42) / 85;
    unsigned int g = ((argb >> 8 & 255) + 42) / 85;
    unsigned int b = ((argb & 255) + 42) / 85;
    return (unsigned char)((r & 2) << 1 | (g & 2) | (b & 2) >> 1 |
                           (r & 1) << 5 | (g & 1) << 4 | (b & 1) << 3);
}

static int present(int window, const sqg_canvas *canvas)
{
    for (int y = 0; y < canvas->h; y++)
        for (int x = 0; x < canvas->w; x++)
            indexed[y * canvas->w + x] = ega_index(canvas->px[y * canvas->stride + x]);
    WindowDraw command = {WD_BLIT, 0, 0, canvas->w, canvas->h, -1, indexed};
    if (win_call(SYS_WINDRAW, window, (uintptr_t)&command) < 0)
        return -1;
    return win_call(SYS_WINFLUSH, window, 0);
}

static int redraw(int window, sqg_canvas *canvas, int enabled)
{
    sqg_fill(canvas, (sqg_rect){0, 0, WIDTH, HEIGHT}, 0xFFAAAAAA);
    sqg_text(canvas, 8, 8, "NATIVE SQGUI", 0xFF000000, 2);
    sqg_fill(canvas, (sqg_rect){8, 30, 144, 20}, enabled ? 0xFF00AA00 : 0xFF0000AA);
    sqg_text(canvas, 14, 36, enabled ? "ON" : "OFF", 0xFFFFFFFF, 1);
    sqg_text(canvas, 8, 59, "Click/Space: toggle", 0xFF000000, 1);
    return present(window, canvas);
}

__attribute__((force_align_arg_pointer))
int sqgui_demo(void)
{
    WindowOpen request = {12, 24, WIDTH + 2, HEIGHT + 11, "sqgui demo", 0};
    int window = win_call(SYS_WINOPEN, (uintptr_t)&request, 0);
    if (window < 0)
        return 1;

    sqg_canvas canvas;
    sqg_canvas_init(&canvas, pixels, WIDTH, HEIGHT, WIDTH);
    int enabled = 0, toggled = 0, painted = 0, failed = redraw(window, &canvas, enabled) < 0;
    while (!failed) {
        WindowEvent event;
        if (win_call(SYS_WINEVENT, (uintptr_t)&event, 0) < 0)
            break;
        if (event.window != window)
            continue;
        if (event.type == WE_CLOSE || (event.type == WE_KEY && event.p1 == 27))
            break;
        if (event.type == WE_PAINT) {
            painted = 1;
        } else if (event.type == WE_KEY && event.p1 == ' ') {
            enabled = !enabled;
            toggled = 1;
        } else if (event.type == WE_DOWN &&
                   sqg_rect_contains((sqg_rect){8, 30, 144, 20}, event.p1 & 65535, event.p1 >> 16)) {
            enabled = !enabled;
            toggled = 1;
        } else {
            continue;
        }
        failed = redraw(window, &canvas, enabled) < 0;
        if (!failed) {
            WindowDraw probe = {WD_PIXEL, 10, 32, 0, 0, 0, 0};
            failed = win_call(SYS_WINDRAW, window, (uintptr_t)&probe) != (enabled ? 2 : 1);
        }
    }
    win_call(SYS_WINCLOSE, window, 0);
    const char *result = failed ? "sqgui: FAIL\n" :
                         painted && toggled ? "sqgui: PASS\n" : "sqgui: closed\n";
    win_call(SYS_PUTS, (uintptr_t)result, 0);
    return failed;
}
