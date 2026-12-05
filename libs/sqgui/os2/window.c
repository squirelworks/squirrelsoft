#include "window.h"

#include <limits.h>

enum {
    SYS_PUTS = 1, SYS_WINOPEN = 37, SYS_WINCLOSE = 38, SYS_WINDRAW = 41,
    SYS_WINFLUSH = 42, SYS_WINEVENT = 43, SYS_WININFO = 44, WD_BLIT = 4,
    FRAME_WIDTH = 2, FRAME_HEIGHT = 12
};

typedef struct {
    int x, y, w, h;
    const char *title;
    int flags;
} WindowOpen;

typedef struct {
    int op, x, y, w, h, colour;
    const uint8_t *pixels;
} WindowDraw;

static int win_call(int number, uintptr_t first, uintptr_t second)
{
    __asm__ volatile ("int $0x80" : "+a"(number) : "b"(first), "c"(second) : "memory", "cc");
    return number;
}

int sqg_os2_open(const char *title, int x, int y, int width, int height)
{
    if (!title || width <= 0 || height <= 0 ||
        width > INT_MAX - FRAME_WIDTH || height > INT_MAX - FRAME_HEIGHT)
        return -1;
    WindowOpen request = {x, y, width + FRAME_WIDTH, height + FRAME_HEIGHT, title, 0};
    int window = win_call(SYS_WINOPEN, (uintptr_t)&request, 0);
    if (window < 0)
        return -1;
    int client[4];
    if (win_call(SYS_WININFO, window, (uintptr_t)client) < 0 ||
        client[2] < width || client[3] < height) {
        sqg_os2_close(window);
        return -1;
    }
    return window;
}

int sqg_os2_close(int window)
{
    return win_call(SYS_WINCLOSE, window, 0);
}

/* The OS window manager retains the 64-colour EGA DAC palette. */
static uint8_t ega_index(uint32_t argb)
{
    unsigned int r = ((argb >> 16 & 255) + 42) / 85;
    unsigned int g = ((argb >> 8 & 255) + 42) / 85;
    unsigned int b = ((argb & 255) + 42) / 85;
    return (uint8_t)((r & 2) << 1 | (g & 2) | (b & 2) >> 1 |
                     (r & 1) << 5 | (g & 1) << 4 | (b & 1) << 3);
}

int sqg_os2_present(int window, const sqg_canvas *canvas, uint8_t *indexed, size_t size)
{
    if (!canvas || !canvas->px || !indexed || canvas->w <= 0 || canvas->h <= 0 ||
        canvas->stride < canvas->w || (size_t)canvas->w > size / (size_t)canvas->h)
        return -1;
    for (int y = 0; y < canvas->h; y++)
        for (int x = 0; x < canvas->w; x++)
            indexed[(size_t)y * canvas->w + x] = ega_index(canvas->px[(size_t)y * canvas->stride + x]);
    WindowDraw command = {WD_BLIT, 0, 0, canvas->w, canvas->h, -1, indexed};
    if (win_call(SYS_WINDRAW, window, (uintptr_t)&command) < 0)
        return -1;
    return win_call(SYS_WINFLUSH, window, 0);
}

int sqg_os2_wait(SqgOs2Event *event)
{
    return win_call(SYS_WINEVENT, (uintptr_t)event, 0);
}

void sqg_os2_puts(const char *message)
{
    win_call(SYS_PUTS, (uintptr_t)message, 0);
}
