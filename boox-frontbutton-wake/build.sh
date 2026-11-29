#!/usr/bin/env bash
# build.sh [zip] - build the Magisk module (default: dist/boox-frontbutton-wake.zip). Needs python3 and a C compiler for
# the device (aarch64, with a static libc): gcc on an aarch64 Linux (such as a proot guest on the device itself),
# elsewhere CC=aarch64-linux-gnu-gcc.
set -eu

here="$(dirname "$(readlink -f "$0")")"
out="${1:-$here/dist/boox-frontbutton-wake.zip}"
mkdir -p "$(dirname "$out")"
zip="$(readlink -f "$out")"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

cp -r "$here/module/." "$tmp"
"${CC:-gcc}" -static -Os -s -Wall -Wextra -Werror -o "$tmp/boox-frontbutton-wake" "$here/boox-frontbutton-wake.c"
rm -f "$zip"
(cd "$tmp" && python3 -I -m zipfile -c "$zip" ./*)
echo "Module built: $zip"
