#!/bin/bash
# Builds the headless harness and runs every check side by side.
#   tests/run.sh            optimised build
#   tests/run.sh asan       address and undefined-behaviour sanitizers
#   tests/run.sh tsan       thread sanitizer
#   tests/run.sh release --draw-every=600   a picture only every 600 ticks, not every 30: for computers without a graphics chip, such as those of CI
#   tests/run.sh release --draw-size=quarter  these pictures with a quarter of the width and height; goes together with --draw-every
#   MOST=8 tests/run.sh     no more than eight scenes at a time (at least 1)
#   tests/run.sh release --steady   scenes go the same way every time, so that a failure can be repeated: for CI
#   PART=2/6 tests/run.sh   only the second sixth of the scenes, to share them among six computers
#   NO_NET=1 tests/run.sh   without the network tests, which need about eight cores
cd "$(dirname "$0")" || exit 1
. ./system.sh
kind=${1:-release}
case $kind in
  release) flags=(-O2) ;;
  asan) flags=(-O1 -gline-tables-only -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all) ;;
  tsan) flags=(-O1 -gline-tables-only -fsanitize=thread) ;;
  *) echo "usage: tests/run.sh [release|asan|tsan] [--draw-every=ticks] [--draw-size=quarter] [--steady]" >&2; exit 2 ;;
esac
options=${*:2}  # nothing: as many pictures as usual, in full, and every run a little different
for o in $options; do
  case $o in --draw-every=[1-9]* | --draw-size=quarter | --steady) ;; *) echo "tests/run.sh: what is $o?" >&2; exit 2 ;; esac
done
if [ "$kind" = tsan ] && [ "$windows" = 1 ]; then
  echo "tests/run.sh: tsan is not supported on Windows" >&2
  exit 2
fi
if [ -n "$PART" ] && ! { [[ $PART =~ ^([0-9]+)/([0-9]+)$ ]] && ((BASH_REMATCH[1] >= 1 && BASH_REMATCH[1] <= BASH_REMATCH[2])); }; then
  echo "tests/run.sh: PART has to be like 2/6" >&2
  exit 2
fi
$py ownership.py || exit 1
./headers.sh || exit 1
$py layers.py || exit 1
$py net_compare_test.py || exit 1
. ./lock.sh
mkdir -p build
bin=build/harness-$kind$exe
echo "building $bin"
clang++ -std=c++17 "${flags[@]}" harness.cpp -o "$bin" "${libs[@]}" || exit 1

runs=("saves" "looks" "looks 1 1 melbourne" "looks 1 1 copy" "looks 1 1 fresh" "play 1 60" "play 2 60" "drive 3 90" "chase 4 90" "jobs 5 90" "audio 8 30"
  "saves 1 1 melbourne" "play 6 60 melbourne" "drive 7 90 melbourne" "chase 9 90 melbourne" "jobs 5 200 melbourne" "party 3 60 8" "party 4 60 8 melbourne"
  "hunted 5 60 8" "hunted 6 60 8 melbourne"
  "shops 1 30" "shops 2 30 6 melbourne" "dips 1 16" "dips 2 16 6 melbourne" "solo 1 45" "solo 2 45 6 melbourne" "early 1 45" "early 2 45 6 melbourne"
  "eyes 1" "eyes 2 0 0 melbourne" "share 1" "share 2 0 0 melbourne" "shifts 1 120" "shifts 2 120 6 melbourne"
  "around 1 230 2" "around 2 230 6 melbourne" "crew 1 110" "crew 2 110 6 melbourne" "jobs 5 90 4" "jobs 5 200 4 melbourne"
  "race 1 2100" "race 5 1700 6 melbourne" "levels 1" "maps 1" "build 1" "build 2 0 0 melbourne" "placed 1 300" "placed 2 300 0 melbourne"
  "closed 1" "closed 2 0 0 melbourne" "closed 7 0 0 fresh" "leaps 1" "leaps 2 0 0 melbourne" "calls 1" "calls 1 0 0 melbourne" "repairs 1" "repairs 2 0 0 melbourne" "sizes" "sizes 1 1 melbourne" "decals 1" "decals 2 0 0 melbourne" "decals 3 0 0 fresh" "reshape 1" "networks 1 8 60" "over 1 10" "shapekeys 1"
  "editor 1" "editor 2 0 0 melbourne" "finds 1" "finds 2 0 0 melbourne" "moved 5 90" "moved 5 200 1 melbourne"
  "made 1" "made 2 4" "made 3 1 melbourne" "made 4 4 melbourne"
  "shaping 1" "shaping 2" "building 1" "building 2 0 0 melbourne" "houses 1" "houses 2 0 0 melbourne"
  "own 1" "taking 1" "blocks 1" "parts 1" "land 1" "blend 1" "across 1" "repair 1" "trees 1" "homes 1" "streets 1" "under 1" "water 1" "solids 1" "shapes 1" "dome 1" "lock 1" "texture 1" "fronts 1" "walls 1" "mixed 1" "exemplar" "pictures 1" "props 1" "props 2 0 0 melbourne"
  "play 1 60 fresh" "drive 3 60 fresh"
  "chase 4 60 fresh" "party 3 60 8 fresh"
  "ambient 1" "ambient 2 0 0 melbourne" "ambient 3 0 0 fresh"
  "made 1 1 fresh")
[ "$kind" = tsan ] && runs=("play 3 20" "chase 4 20" "audio 8 30" "party 3 20 8" "hunted 5 25 8" "crew 1 110" "race 1 230" "shops 1 30" "dips 1 16" "solo 1 45"
  "early 1 45" "eyes 1" "share 1" "shifts 1 120"
  "around 1 230 2" "build 1" "build 2 0 0 melbourne" "decals 1" "editor 1" "finds 2 0 0 melbourne" "houses 1" "houses 2 0 0 melbourne" "reshape 1" "shapekeys 1")
if [ -n "$PART" ]; then
  long=() short=()  # the long ones go first, or one computer could get most of them
  for s in "${runs[@]}"; do
    case $s in jobs\ * | race\ * | editor\ * | ambient\ *) long+=("$s") ;; *) short+=("$s") ;; esac
  done
  all=("${long[@]}" "${short[@]}")
  runs=()
  for ((i = ${PART%/*} - 1; i < ${#all[@]}; i += ${PART#*/})); do runs+=("${all[$i]}"); done
fi
pids=()
for i in "${!runs[@]}"; do
  while [ "$(jobs -rp | wc -l)" -ge "$most" ]; do wait -n 2>/dev/null || sleep .2; done  # the bash of macOS does not know wait -n
  # shellcheck disable=SC2086  # the words of a run are separate arguments
  "./$bin" ${runs[$i]} $options >"build/$kind-$i.log" 2>&1 &
  pids+=($!)
done
failed=0
for i in "${!runs[@]}"; do
  if wait "${pids[$i]}"; then
    echo "ok    ${runs[$i]}"
  else
    failed=1
    echo "FAIL  ${runs[$i]}  (tests/build/$kind-$i.log)"
    tail -n 30 "build/$kind-$i.log"
  fi
done
if [ -n "$NO_NET" ]; then
  echo "skip  net (NO_NET is set)"
else
  ./net.sh "$kind" || failed=1  # in real time, so not beside the others
fi
exit $failed
