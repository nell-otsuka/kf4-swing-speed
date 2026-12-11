#!/usr/bin/env bash
# Builds and tests the mod on Windows (Git Bash) with the compiler and game headers of a Holyland release:
#   ./build.sh <Holyland's folder>      (the one with holyland.exe and content/)
set -euo pipefail
cd "$(dirname "$0")"
holyland=${1:?"give Holyland's folder"}
mod=kf4-swing-speed
out=$mod/bin/windows-x64/swing_speed.dll
src=$holyland/content/src
clang=$holyland/content/toolchain/llvm-mingw/bin/clang.exe
interface=$(tr -d '\r\n' < "$src/modding/game_interface.txt")
flags=(-O2 "-DGAME_INTERFACE=\"$interface\"" -I"$src/modding/include" -I"$src/port/include" -I"$src/decomp/src/game"
    -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char -fno-common -fgnu89-inline
    -fno-delete-null-pointer-checks -fno-stack-protector -mno-ms-bitfields -fvisibility=hidden)
mkdir -p "$(dirname "$out")" build
"$clang" -shared -s "${flags[@]}" -o "$out" "$mod/src/plugin.c"
"$clang" "${flags[@]}" -o build/test.exe test/test.c
./build/test.exe "$out"
echo "built $out for game interface $interface"
