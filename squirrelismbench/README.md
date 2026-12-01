# SquirrelISMBench

**Status: Active (S8.1 + S8.1b + S8.2 Soft HID + S8.3 + S8.4a + S8.4b + S8.4b′)**

Soft-side test harness for International Squirrel Machines **consumer** devices
(Eric): keyboard, mouse, typewriter, RAM module, **printer**, Soft-proposed
**plotter**, Soft S8.3 **PSU / UPS**, Soft S8.2 **mock USB HID** framing, and
Soft S8.4b Soft **storage** Soft erase/program Soft bench.

```
make -C squirrelismbench
make -C squirrelismbench test
./build/squirrelismbench demo
```

## Commands

| Command | Purpose |
|---------|---------|
| `keyboard-test` | Matrix press/release self-test |
| `typewriter-test` | 4×12 typewriter matrix |
| `mouse-test` | Sensor clamp, scroll, buttons |
| `memory-test` | SPD XOR + walking/checker/LCG (NR Ch. 7.1); `--spd-cdc` Soft #203; `--live-march` Soft #204 Soft host Soft-driven Soft march |
| `printer-test` | Motor/paper/head synthetic self-test (ISM #5) |
| `plotter-test` | Workspace + path; midpoints via NR Ch. 3.1 lerp |
| `psu-test` | PSU load steps + telemetry (S8.3; NR Ch. 4.1 Simpson) |
| `ups-test` | UPS load + capacity/SOC (S8.3; NR Ch. 4.1 Simpson) |
| `hid-test` | Soft S8.2 SQHID1 mock USB HID (`mock` / `.sqhid`) |
| `keyboard-hid` / `mouse-hid` | One live USB boot-report check on Linux with libusb |
| `storage-test` | Soft S8.4b Soft SD/eMMC Soft erase/program (NR Ch. 7.1 LCG) |
| `demo` | All against fixtures |

## Live USB HID on Linux

Build with the `libusb-1.0` development package and `pkg-config`. Connect a
dedicated test device and use its USB vendor and product IDs:

```sh
./build/squirrelismbench keyboard-hid --transport live --device 1234:5678
```

Use `mouse-hid` for a mouse. The process needs permission to open the USB
device and briefly takes the selected boot interface away from the kernel.
It waits up to five seconds for one report and prints only the report length.
Windows and macOS live backends are tracked in #207. CI remains hardware-free.

## Numerical Recipes

- RAM random patterns: Park–Miller LCG (NR **Ch. 7.1** class)
- Plotter polyline midpoints: `sqn_lerp` (NR **Ch. 3.1**)
- PSU/UPS schedule energy: Soft composite Simpson (NR **Ch. 4.1** class)

Soft original code only — no NR listings.

## Related

Victor warship / bomber Soft checks live in `squirrelshipbench/` (S8.5).
