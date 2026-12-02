#!/bin/sh
set -e
BUILD=${1:-build}
cd "$(dirname "$0")/.."
"$BUILD/squirrelramtest" show --iface fixtures/memory/interface.ismem | grep -q 'xor=ok'
"$BUILD/squirrelramtest" show --iface fixtures/memory/interface.ismem | grep -q 'LY68L6400SLIT'
"$BUILD/squirrelramtest" show --iface fixtures/memory/interface.ismem --spd-cdc fixtures/memory/cdc-spd-stub.sqspd | grep -q 'spd-cdc: applied'
"$BUILD/squirrelramtest" selftest --iface fixtures/memory/interface.ismem --report "$BUILD/cli-ramtest-report.txt" | grep -q 'PASS'
"$BUILD/squirrelramtest" selftest --iface fixtures/memory/interface.ismem --spd-cdc fixtures/memory/cdc-spd-stub.sqspd --report "$BUILD/cli-ramtest-cdc-report.txt" | grep -q 'PASS'
"$BUILD/squirrelramtest" selftest --iface fixtures/memory/interface.ismem --live-march stub --report "$BUILD/cli-ramtest-live-report.txt" | grep -q 'live march'
"$BUILD/squirrelramtest" selftest --iface fixtures/memory/interface.ismem --live-march fixtures/memory/live-stub.sqmem --report "$BUILD/cli-ramtest-sqmem-report.txt" | grep -q 'PASS'
grep -q 'result: PASS' "$BUILD/cli-ramtest-report.txt"
"$BUILD/squirrelramtest" demo | grep -q 'PASS'

usage_error() {
    status=0
    "$BUILD/squirrelramtest" "$@" > /dev/null 2>&1 || status=$?
    if [ "$status" -ne 2 ]; then
        echo "expected usage error for: $* (got $status)" >&2
        exit 1
    fi
}

# A typo or missing endpoint must never fall back to a passing fixture run.
report="$BUILD/rejected-ramtest-$$.txt"
usage_error selftest --ifcae invalid.ismem --report "$report"
usage_error selftest --report "$report" --live-march
usage_error selftest --iface --report "$report"
usage_error show --live-march stub
usage_error demo --iface fixtures/memory/interface.ismem
[ ! -e "$report" ]
echo "cli_smoke ok"
