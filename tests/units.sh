#!/bin/bash
# Builds tests/units.cpp and runs every check in it side by side. Needs clang, but no Mac: this is what the Linux part of CI runs.
#   tests/units.sh            address and undefined-behaviour sanitizers
#   tests/units.sh release    optimised, as the game is built
cd "$(dirname "$0")" || exit 1
exe=''
case $(uname) in
  MINGW* | MSYS*)
    exe=.exe
    # The standalone layer tests need the sanitizer runtime, but none of system.sh's SDL dependencies.
    export PATH="$PATH:$(cygpath -u "$(clang++ -print-resource-dir)")/lib/windows"
    ;;
esac
kind=${1:-asan}
case $kind in
  asan) flags=(-O1 -gline-tables-only -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all) ;;
  release) flags=(-O2) ;;
  *) echo "usage: tests/units.sh [asan|release]" >&2; exit 2 ;;
esac
mkdir -p build
bin=build/units-$kind$exe
echo "building $bin"
clang++ -std=c++17 "${flags[@]}" -Wall -Wno-unused units.cpp -o "$bin" -pthread || exit 1

runs=(core net snapshot roads levels maps shaping solids)
pids=()
for r in "${runs[@]}"; do
  "./$bin" "$r" >"build/units-$kind-$r.log" 2>&1 &
  pids+=($!)
done
failed=0
for i in "${!runs[@]}"; do
  if wait "${pids[$i]}"; then
    echo "ok    units ${runs[$i]}"
  else
    failed=1
    echo "FAIL  units ${runs[$i]}  (tests/build/units-$kind-${runs[$i]}.log)"
    tail -n 30 "build/units-$kind-${runs[$i]}.log"
  fi
done
exit $failed
