# squirrelsoft

Application suite for Squirrel-OS/2 and host development.

All code here is project-native. Product names below are original Squirrelsoft
titles for clean-room reimplementations inspired by well-known CAD, GNSS, and
audio-analysis workflows — not ports of proprietary binaries or copyrighted
libraries.

| Directory | Program | Inspired domain |
|-----------|---------|-----------------|
| `squirrelstation/` | **SquirrelStation** | MicroStation-class 3D design / DGN-style CAD |
| `squirrelcad/` | **SquirrelCAD** | AutoCAD-class 2D/3D drafting |
| `squirrelgnss/` | **SquirrelGNSS** | Continuous satellite / GPS land surveying (desktop + Android JNI measurement feed) |
| `squirrelsound/` | **SquirrelSound** | Spectral sound analyzer (`sqdsp`) + phone Spectroid UI |
| `squirrelqr/` | **SquirrelQR** | Phone QR code reader only |
| `squirrelsuica/` | **SquirrelSuica** | FeliCa Suica/PASMO reader with station-name history (USB + Android) |
| `squirrelcalc/` | **SquirrelCalc** | Graphing calculator on `libs/sqmath` + `libs/sqgui` (desktop) |
| `squirrelpaint/` | **SquirrelPaint** | Paint program on `libs/sqgui` (desktop; freestanding core) |
| `squirrelgames/` | **SquirrelGames** | Patience, Mines, Hearts, Bridge, Chess and Tiles on `libs/sqgui` (desktop; freestanding core) |
| `squirreldebug/` | **SquirrelDebug** | Debugger for Squirrel OS/2 over QEMU's gdbstub or a serial line, on `libs/sqgui` (desktop; freestanding core) |
| `squirrelflightlab/` | **Fighter Jet Flight Lab** (SquirrelFlightLab) | ISM fighter-jet aero / flight-dynamics / avionics lab (desktop scaffold) |
| `squirrelismbench/` | **SquirrelISMBench** | Soft HID/device bench harness for ISM consumer gear (keyboard, mouse, typewriter, RAM, printer, plotter, PSU/UPS, …) |
| `squirrelhilbench/` | **SquirrelHILBench** | ISM fighter HIL bench UI (mock profile, channel health, stimulus, Flight Lab replay CSV) |
| `squirrelmcstubs/` | **SquirrelMCStubs** | Soft mission-computer stubs for fighter ICD (not flight software) |
| `squirrelkbdcfg/` | **SquirrelKbdCfg** | Eric ISM keyboard layout map + firmware configurator (Soft #180) |
| `squirrelhudtool/` | **SquirrelHUDTool** | ISM fighter HUD/HMI symbology & page layout CLI (Soft tooling) |
| `squirrelshipbench/` | **SquirrelShipBench** | Soft harness for Victor warship hydro/board + bomber heat-flux stubs |
| `squirrelmousecfg/` | **SquirrelMouseCfg** | Eric ISM mouse DPI profiles + button remap (Soft #181) |
| `squirrelbusmon/` | **SquirrelBusMon** | ISM avionics data-bus analyzer (decode / filter / replay; Soft tooling) |
| `squirrelramtest/` | **SquirrelRamTest** | Eric ISM RAM-module SPD + fixture self-test (Soft #182) |

## Build

Requires a C11 toolchain (`gcc` or `clang`) and `make`.
Live spectrum UI optionally uses SDL2 + ALSA (`pkg-config sdl2 alsa`).

```bash
make            # build C programs
make test       # C + QR/Suica smoke tests
make clean
```

SquirrelQR is a native app (`squirrelqr/android/`); `squirrelqr/web-demo/` is an
unsupported browser demo (`make -C squirrelqr serve`).

Suica demo (no card reader required):

```bash
python3 squirrelsuica/suica_read.py --demo
```

## CI

`.github/workflows/ci.yml` runs on every push to `main` and every pull request:

- `make test` on Ubuntu and Windows, covering the C tools and Python smokes.
  Routine CI records macOS desktop validation as unverified. For dedicated macOS validation,
  select **Include macOS desktop tests** when running the **CI** workflow manually.
- `./gradlew :app:assembleDebug :app:testDebugUnitTest` for each Android app, each in its own job.

It builds debug only. It needs no signing secrets and never builds or uploads release bundles (`.aab`).

`.github/workflows/release.yml` is the release button: run it from the Actions tab for one app (or `desktop` for the suite), and it runs `make test` on all three OSes, builds the signed APK when relevant, packages every selected desktop program (Windows zip/MSI, macOS `.app` in `.dmg`, Linux AppImage + `.deb`) into a **draft** Release. See [docs/RELEASING.md](docs/RELEASING.md) and [docs/packaging.md](docs/packaging.md).

## Layout

```
squirrelsoft/
├── README.md
├── ROADMAP.md
├── Makefile
├── squirrelstation/
├── squirrelcad/
├── squirrelgnss/
├── squirrelsound/     # FFT analyzer + live mic Spectroid UI (desktop + Android)
├── squirrelqr/        # QR code reader (Android; desktop planned; web-demo/ unsupported)
├── squirrelsuica/     # FeliCa reader only (nfcpy + Android NFC-F)
├── squirrelcalc/      # graphing calculator window (sqmath + sqgui)
├── squirrelpaint/     # paint program (sqgui; PNG, BMP and PPM)
├── squirrelgames/     # card and board games (sqgui)
└── squirreldebug/     # debugger over QEMU's gdbstub or serial (sqgui)
```

## License

Squirrelsoft is free software under the GNU General Public License,
version 3 ([LICENSE](LICENSE)). The Gradle wrapper scripts and jars in the
Android projects (`gradlew`, `gradlew.bat`, `gradle/wrapper/`) are Gradle's
own files under the Apache License 2.0, as their headers say.

## License posture

Original Squirrelsoft source. Do not drop proprietary MicroStation, AutoCAD,
vendor GNSS firmware, or Numerical Recipes book code into this tree.
SquirrelSound implements standard spectral methods from first principles.
Suica support is **read-only** balance/history via published FeliCa services.
