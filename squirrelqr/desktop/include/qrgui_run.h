/* The SquirrelQR window loop (qrgui_sdl.c with SDL2, qrgui_nosdl.c without). */
#ifndef QRGUI_RUN_H
#define QRGUI_RUN_H

/* Open the result window, optionally loading first_file or selecting a
 * screen region first. Stop after max_frames frames when > 0 (CI).
 * Returns 0 on normal exit or cancellation, or 2 if no window opens. */
int qr_gui_run(const char *first_file, int scan_region, int max_frames);

#endif
