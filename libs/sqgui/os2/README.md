# Native Squirrel OS/2 demo

Build the freestanding ELF32 demo with Zig:

```sh
sh libs/sqgui/os2/build.sh
```

The build links the existing `sqgui` drawing core and discards its unused
host file output. The demo converts the 32-bit canvas to the window
manager's indexed palette, then submits it through the native window ABI.
It draws again when it receives a paint event. Click the toggle or press
Space to change its state. Esc or the close box dismisses the window.

Native programs can reuse `window.c` and `window.h`. The backend accepts
caller-owned canvas and conversion buffers. It opens a window sized for
the canvas, presents pixels, and returns native events to the caller.

To test in QEMU, build the protected-mode `os.img` with Squirrel OS/2's
`tools/build.sh`, then create a scratch SQFS disk:

```sh
python3 "$OS2/tools/sqfs.py" demo.img format 1024
python3 "$OS2/tools/sqfs.py" demo.img put libs/sqgui/build/sqguidemo sqguidemo
screen=$(python3 "$OS2/tools/qemu_screen.py" --disk demo.img "$OS2/build/os.img" \
  'run sqguidemo' '<ret>' '<pause>' '<pause>' '<pause>' '<pause>' '<pause>' \
  '<spc>' '<pause>' '<alt-f4>' '<wait-text:sqgui: PASS>')
printf '%s\n' "$screen" | grep -F 'sqgui: PASS'
```

The demo prints PASS after receiving a paint event, handling a toggle,
and successfully submitting both frames to the window manager.
