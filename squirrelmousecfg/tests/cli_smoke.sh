#!/bin/sh
set -e
BUILD=${1:-build}
cd "$(dirname "$0")/.."
"$BUILD/squirrelmousecfg" show --iface fixtures/mouse/interface.ismhid | grep -q 'dpi profile'
"$BUILD/squirrelmousecfg" show --iface fixtures/mouse/interface.ismhid | grep -q 'side1'
"$BUILD/squirrelmousecfg" dpi-set 1600 --iface fixtures/mouse/interface.ismhid | grep -q 'active_dpi=1600'
"$BUILD/squirrelmousecfg" button-map side1 forward --iface fixtures/mouse/interface.ismhid | grep -q 'side1 -> forward'
"$BUILD/squirrelmousecfg" demo | grep -q 'round-trip ok'

edits="$BUILD/mouse-edit-$$"
mkdir "$edits"
trap 'rm -f "$edits/dpi.sqms" "$edits/remapped.sqms" "$edits/invalid.sqms"; rmdir "$edits"' 0
"$BUILD/squirrelmousecfg" dpi-set 1200 --out "$edits/dpi.sqms"
"$BUILD/squirrelmousecfg" button-map side1 forward --out "$edits/remapped.sqms" --iface "$edits/dpi.sqms"
"$BUILD/squirrelmousecfg" cfg-read "$edits/remapped.sqms" | grep -q 'dpi=1200 buttons=5'
settings=$("$BUILD/squirrelmousecfg" show --iface "$edits/remapped.sqms")
printf '%s\n' "$settings" | grep -q 'side1 -> forward'
printf '%s\n' "$settings" | grep -q '1200[*]'
if "$BUILD/squirrelmousecfg" dpi-set 400 --out "$edits/remapped.sqms"; then
    echo 'existing export was overwritten' >&2
    exit 1
fi
"$BUILD/squirrelmousecfg" cfg-read "$edits/remapped.sqms" | grep -q 'dpi=1200'
if "$BUILD/squirrelmousecfg" dpi-set 1200oops --out "$edits/invalid.sqms"; then
    echo 'invalid CPI was accepted' >&2
    exit 1
fi
[ ! -e "$edits/invalid.sqms" ]
echo "cli_smoke ok"
