# SquirrelMouseCfg

**Status: Soft #181 scaffold** (DPI profiles + button remap + SQMS1 round-trip)

Soft companion for **Eric’s ISM mouse**: DPI steps/profiles and button mapping.
Hardware SoT is
[`international-squirrel-machines/mouse/`](https://github.com/squirelworks/international-squirrel-machines/tree/main/mouse)
(ISM interface #90 when published). Soft does **not** design PCBs or shells.
`squirrelismbench/` remains the HID bench harness; this app is the settings UI.

```
make -C squirrelmousecfg
make -C squirrelmousecfg test
./build/squirrelmousecfg demo
```

## Commands

| Command | Purpose |
|---------|---------|
| `show [--iface FILE]` | Print DPI steps/profile and button map from fixture |
| `dpi-set CPI [--iface FILE] [--out NEW_FILE]` | Select or add a DPI step and optionally export the edited profile |
| `button-map PHYS ACT [--iface FILE] [--out NEW_FILE]` | Remap a physical button and optionally export the edited profile |
| `cfg-write FILE` | Write Soft mouse-config blob |
| `cfg-read FILE` | Reload Soft config blob and verify round-trip |
| `demo` | show + dpi/button edits + write/read temp cfg |

From the `squirrelmousecfg` directory, use the first edited SQMS1 profile
as the input to the second edit:

```sh
./build/squirrelmousecfg dpi-set 1600 --out build/dpi.sqms
./build/squirrelmousecfg button-map side1 forward --iface build/dpi.sqms --out build/remapped.sqms
./build/squirrelmousecfg show --iface build/remapped.sqms
```

Choose a new path for each `--out`. Omitting it previews the edit without
writing a file.

## Related

- Soft harness (sensor/scroll/button self-test): `squirrelismbench/`
- Keyboard configurator: Soft #180 (`squirrelkbdcfg/`)
- RAM self-test (later): Soft #182
- Fighter Flight Lab is Steve’s app (`squirrelflightlab/`) — not duplicated here
