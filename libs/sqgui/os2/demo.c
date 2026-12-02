#include "window.h"

enum { WIDTH = 160, HEIGHT = 72 };

static uint32_t pixels[WIDTH * HEIGHT];
static uint8_t indexed[WIDTH * HEIGHT];

static int redraw(int window, sqg_canvas *canvas, int enabled)
{
    sqg_fill(canvas, (sqg_rect){0, 0, WIDTH, HEIGHT}, 0xFFAAAAAA);
    sqg_text(canvas, 8, 8, "NATIVE SQGUI", 0xFF000000, 2);
    sqg_fill(canvas, (sqg_rect){8, 30, 144, 20}, enabled ? 0xFF00AA00 : 0xFF0000AA);
    sqg_text(canvas, 14, 36, enabled ? "ON" : "OFF", 0xFFFFFFFF, 1);
    sqg_text(canvas, 8, 59, "Click/Space: toggle", 0xFF000000, 1);
    return sqg_os2_present(window, canvas, indexed, sizeof(indexed));
}

__attribute__((force_align_arg_pointer))
int sqgui_demo(void)
{
    int window = sqg_os2_open("sqgui demo", 12, 24, WIDTH, HEIGHT);
    if (window < 0) {
        sqg_os2_puts("sqgui: cannot open the canvas window\n");
        return 1;
    }

    sqg_canvas canvas;
    sqg_canvas_init(&canvas, pixels, WIDTH, HEIGHT, WIDTH);
    int enabled = 0, toggled = 0, painted = 0, failed = redraw(window, &canvas, enabled) < 0;
    while (!failed) {
        SqgOs2Event event;
        if (sqg_os2_wait(&event) < 0) {
            failed = 1;
            break;
        }
        if (event.window != window)
            continue;
        if (event.type == SQG_OS2_CLOSE || (event.type == SQG_OS2_KEY && event.p1 == 27))
            break;
        if (event.type == SQG_OS2_PAINT) {
            painted = 1;
        } else if (event.type == SQG_OS2_KEY && event.p1 == ' ') {
            enabled = !enabled;
            toggled = 1;
        } else if (event.type == SQG_OS2_DOWN &&
                   sqg_rect_contains((sqg_rect){8, 30, 144, 20}, event.p1 & 65535, event.p1 >> 16)) {
            enabled = !enabled;
            toggled = 1;
        } else {
            continue;
        }
        failed = redraw(window, &canvas, enabled) < 0;
    }
    if (sqg_os2_close(window) < 0)
        failed = 1;
    const char *result = failed ? "sqgui: FAIL\n" :
                         painted && toggled ? "sqgui: PASS\n" : "sqgui: closed\n";
    sqg_os2_puts(result);
    return failed;
}
