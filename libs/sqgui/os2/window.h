#ifndef SQGUI_OS2_WINDOW_H
#define SQGUI_OS2_WINDOW_H

#include "sqgui.h"

enum {
    SQG_OS2_KEY = 1, SQG_OS2_DOWN = 2, SQG_OS2_CLOSE = 6, SQG_OS2_PAINT = 8
};

typedef struct { int type, window, p1, p2; } SqgOs2Event;

/* Open a window for a canvas of the given client size. */
int sqg_os2_open(const char *title, int x, int y, int width, int height);
int sqg_os2_close(int window);

/* Convert and present using caller-owned scratch space (one byte per pixel). */
int sqg_os2_present(int window, const sqg_canvas *canvas, uint8_t *indexed, size_t size);

/* Wait for an event. Coordinates on DOWN are packed into p1 as unsigned x/y. */
int sqg_os2_wait(SqgOs2Event *event);
void sqg_os2_puts(const char *message);

#endif
