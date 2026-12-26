#!/bin/bash
# Proves that a change alters nothing: plays the same scenes in two versions of the game and compares world, sound and picture.
#   tests/compare.sh              the working copy against the last commit
#   tests/compare.sh <commit>     the working copy against that commit
# When both compile to the same program nothing needs playing; ALWAYS_PLAY=1 does it all the same.
# World, sound and picture must match exactly.
# The harness of the working copy is used for both, if it compiles with both. Compare only on one machine: other compilers may round differently.
cd "$(dirname "$0")/.." || exit 1
case $(uname) in MINGW* | MSYS*) echo "tests/compare.sh: only supported on macOS" >&2; exit 2 ;; esac
ref=${1:-HEAD}
git rev-parse --verify --quiet "$ref^{commit}" >/dev/null || { echo "no such commit: $ref" >&2; exit 2; }
. tests/lock.sh
out=$PWD/tests/build/compare
rm -rf "$out"
mkdir -p "$out/old/tests"
git archive "$ref" | tar -x -C "$out/old" || exit 1
cp tests/harness.cpp tests/*_test.inc "$out/old/tests/"
build() {  # <folder with gridlock.cpp> <program>
  clang++ -std=c++17 -O2 "$1/tests/harness.cpp" -o "$2" \
    -framework Cocoa -framework OpenGL -framework CoreText \
    -framework CoreGraphics -framework AudioToolbox
}
echo "building $ref and the working copy"
# A harness that uses names which the old version does not have yet cannot be built with it: then each version gets its own.
{ build "$out/old" "$out/a" 2>"$out/a.log" || {
  echo "the harness of the working copy does not fit $ref; using the one from there"
  git archive "$ref" tests | tar -x -C "$out/old" && build "$out/old" "$out/a"; }; } & a=$!
build . "$out/b" & b=$!
wait $a && wait $b || exit 1

# Every section of the program, code and data; the identity stamp is not in a section.
for v in a b; do
  objdump -s "$out/$v" 2>/dev/null | tail -n +3 | grep -q . || { echo "objdump cannot read the programs, so they cannot be compared" >&2; exit 2; }
done
contents() { objdump -s "$1" | tail -n +3 | shasum; }
if [ "$(contents "$out/a")" = "$(contents "$out/b")" ]; then
  echo "the compiled programs are identical"
  [ -z "$ALWAYS_PLAY" ] && exit 0
else
  echo "the compiled programs differ: playing both"
fi

scenes=("play 1 60" "drive 3 90" "chase 4 90" "jobs 5 90")
# Melbourne too, if the old version has it.
[ -e "$out/old/src/city/00_melbourne_data.inc" ] && scenes+=("play 6 60 melbourne" "drive 7 90 melbourne" "chase 9 90 melbourne" "jobs 5 200 melbourne")
failed=0
pids=()
for v in a b; do
  for s in "${scenes[@]}"; do
    # shellcheck disable=SC2086  # the words of a scene are separate arguments
    TRACE="$out/$v-${s// /-}.txt" "$out/$v" $s >"$out/$v-${s// /-}.log" 2>&1 &
    pids+=($!)
  done
done
for p in "${pids[@]}"; do wait "$p" || failed=1; done
[ $failed = 1 ] && echo "a run failed: see tests/build/compare/*.log"
for s in "${scenes[@]}"; do
  n=${s// /-}
  line="$s:"
  col=2
  for what in world sound picture; do
    read -r count first < <(paste -d' ' "$out/a-$n.txt" "$out/b-$n.txt" | awk -v c=$col '$c != $(c + 4) {if (!n++) t = $1 / 60} END {print n + 0, t + 0}')
    lines=$(wc -l <"$out/a-$n.txt")
    if [ "$lines" -eq 0 ] || [ "$lines" -ne "$(wc -l <"$out/b-$n.txt")" ]; then
      line+="  $what INCOMPLETE" failed=1
    elif [ "$count" -eq 0 ]; then
      line+="  $what same"
    else
      line+="  $what DIFFERS from $first s ($count of $((lines)))" failed=1
    fi
    col=$((col + 1))
  done
  echo "$line"
done
exit $failed
