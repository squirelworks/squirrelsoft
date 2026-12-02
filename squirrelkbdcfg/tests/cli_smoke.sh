#!/bin/sh
set -e
BUILD=${1:-build}
cd "$(dirname "$0")/.."
"$BUILD/squirrelkbdcfg" show --iface fixtures/keyboard-60/interface.ismhid | grep -q ESC
"$BUILD/squirrelkbdcfg" demo | grep -q 'round-trip ok'
fixture=fixtures/keyboard-60/interface.ismhid
"$BUILD/squirrelkbdcfg" layout-swap --iface "$fixture" A ENT "$BUILD/swapped.sqkb"
"$BUILD/squirrelkbdcfg" cfg-read "$BUILD/swapped.sqkb" | grep -q 'layout=60-percent keys=7'
tr -d '\r' < "$BUILD/swapped.sqkb" | grep -qx 'key A: 3 13'
tr -d '\r' < "$BUILD/swapped.sqkb" | grep -qx 'key ENT: 2 1'
tr -d '\r' < "$BUILD/swapped.sqkb" | grep -qx 'key S: 2 2'
"$BUILD/squirrelkbdcfg" layout-swap --iface "$BUILD/swapped.sqkb" A ENT "$BUILD/restored.sqkb"
cmp "$BUILD/demo.sqkb" "$BUILD/restored.sqkb"
if "$BUILD/squirrelkbdcfg" layout-swap A UNKNOWN "$BUILD/swapped.sqkb"; then
    echo "unknown key was accepted" >&2
    exit 1
fi
tr -d '\r' < "$BUILD/swapped.sqkb" | grep -qx 'key A: 3 13'
echo "cli_smoke ok"
