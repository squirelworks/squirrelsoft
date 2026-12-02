#!/usr/bin/env bash
# Test the macOS dependency walk using small stand-ins for the native tools.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/stage" "$tmp/deps" "$tmp/bin" "$tmp/out"
touch "$tmp/stage/demo" "$tmp/stage/plugin.so" "$tmp/deps/"lib{A,B,C,D}.dylib
export PACKAGE_TEST_DEPS="$tmp/deps" PACKAGE_TEST_LOG="$tmp/rewrites"
export PACKAGE_TEST_BUNDLE="$tmp/captured.app"

cat > "$tmp/bin/otool" <<'EOF'
#!/bin/sh
printf '%s:\n' "$2"
case "${2##*/}" in
  demo) dep=libA ;;
  libA.dylib) dep=libB ;;
  libB.dylib) dep=libC ;;
  libC.dylib) dep=libA ;;
  plugin.so) dep=libD ;;
  libD.dylib) exit 0 ;;
  *) exit 1 ;;
esac
printf '\t%s/%s.dylib (compatibility version 1.0.0, current version 1.0.0)\n' "$PACKAGE_TEST_DEPS" "$dep"
EOF
cat > "$tmp/bin/install_name_tool" <<'EOF'
#!/bin/sh
case "$1" in
  -change) printf '%s %s\n' "${4##*/}" "$3" >> "$PACKAGE_TEST_LOG" ;;
  -id) ;;
  *) exit 1 ;;
esac
EOF
cat > "$tmp/bin/hdiutil" <<'EOF'
#!/bin/sh
while [ "$1" != -srcfolder ]; do shift; done
cp -a "$2/Demo.app" "$PACKAGE_TEST_BUNDLE"
for arg; do :; done
touch "$arg"
EOF
chmod +x "$tmp/bin/"*
PATH="$tmp/bin:$PATH" bash "$here/pkg_macos.sh" "$tmp/stage" Demo demo 1.2.3 "$tmp/out"

for dep in libA libB libC libD; do
  if [ ! -f "$PACKAGE_TEST_BUNDLE/Contents/Frameworks/$dep.dylib" ]; then
    echo "Missing bundled dependency: $dep.dylib" >&2
    exit 1
  fi
done
grep -Fxq 'demo @executable_path/../Frameworks/libA.dylib' "$PACKAGE_TEST_LOG"
grep -Fxq 'libA.dylib @executable_path/../Frameworks/libB.dylib' "$PACKAGE_TEST_LOG"
grep -Fxq 'libB.dylib @executable_path/../Frameworks/libC.dylib' "$PACKAGE_TEST_LOG"
grep -Fxq 'libC.dylib @executable_path/../Frameworks/libA.dylib' "$PACKAGE_TEST_LOG"
grep -Fxq 'plugin.so @executable_path/../Frameworks/libD.dylib' "$PACKAGE_TEST_LOG"
[ "$(wc -l < "$PACKAGE_TEST_LOG")" -eq 5 ]
echo 'macOS packaging dependency smoke passed'
