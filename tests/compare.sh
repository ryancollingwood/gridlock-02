#!/bin/bash
# Proves that a change alters nothing: plays the same scenes in two versions of the game and compares world, sound and picture.
#   tests/compare.sh              the working copy against the last commit
#   tests/compare.sh <commit>     the working copy against that commit
# When both compile to the same program nothing needs playing; ALWAYS_PLAY=1 does it all the same.
# World and sound must match exactly. Now and then a single picture differs between two runs of one program, so 1 in 100 may.
# The harness of the working copy is used for both. Compare only on one machine: other compilers may round differently.
cd "$(dirname "$0")/.." || exit 1
ref=${1:-HEAD}
git rev-parse --verify --quiet "$ref^{commit}" >/dev/null || { echo "no such commit: $ref" >&2; exit 2; }
out=$PWD/tests/build/compare
rm -rf "$out"
mkdir -p "$out/old/tests"
git archive "$ref" | tar -x -C "$out/old" || exit 1
cp tests/harness.cpp "$out/old/tests/"
build() {  # <folder with gridlock.cpp> <program>
  clang++ -std=c++17 -O2 "$1/tests/harness.cpp" -o "$2" \
    -framework Cocoa -framework OpenGL -framework CoreText \
    -framework CoreGraphics -framework AudioToolbox
}
echo "building $ref and the working copy"
build "$out/old" "$out/a" & a=$!
build . "$out/b" & b=$!
wait $a && wait $b || exit 1

# Every section of the program, code and data; the identity stamp is not in a section.
contents() { objdump -s "$1" | tail -n +3 | shasum; }
if [ "$(contents "$out/a")" = "$(contents "$out/b")" ]; then
  echo "the compiled programs are identical"
  [ -z "$ALWAYS_PLAY" ] && exit 0
else
  echo "the compiled programs differ: playing both"
fi

scenes=("play 1 60" "drive 3 90" "chase 4 90" "jobs 5 90")
failed=0
pids=()
for v in a b; do
  for s in "${scenes[@]}"; do
    # shellcheck disable=SC2086  # the words of a scene are separate arguments
    TRACE="$out/$v-${s%% *}.txt" "$out/$v" $s >"$out/$v-${s%% *}.log" 2>&1 &
    pids+=($!)
  done
done
for p in "${pids[@]}"; do wait "$p" || failed=1; done
[ $failed = 1 ] && echo "a run failed: see tests/build/compare/*.log"
for s in "${scenes[@]}"; do
  n=${s%% *}
  line="$n:"
  col=2
  for what in world sound picture; do
    read -r count first < <(paste -d' ' "$out/a-$n.txt" "$out/b-$n.txt" | awk -v c=$col '$c != $(c + 4) {if (!n++) t = $1 / 60} END {print n + 0, t + 0}')
    lines=$(wc -l <"$out/a-$n.txt")
    if [ "$lines" -eq 0 ] || [ "$lines" -ne "$(wc -l <"$out/b-$n.txt")" ]; then
      line+="  $what INCOMPLETE" failed=1
    elif [ "$count" -eq 0 ]; then
      line+="  $what same"
    elif [ $what = picture ] && [ $((count * 100)) -le "$lines" ]; then
      line+="  $what same but for $((count)) of $((lines))"
    else
      line+="  $what DIFFERS from $first s" failed=1
    fi
    col=$((col + 1))
  done
  echo "$line"
done
exit $failed
