#!/bin/bash
# Checks that every layer header stands on its own: it compiles without the rest of the game, and takes in only the layers it may use.
cd "$(dirname "$0")/.." || exit 1
failed=0
check() {  # <header> <what may be included: names in src/, separated by |>
  local h=src/$1.h files
  if ! clang++ -std=c++17 -fsyntax-only -Wall -Wno-unused -Wno-pragma-once-outside-header -x c++ "$h"; then
    echo "$h: does not compile alone"
    return 1
  fi
  files=$(clang++ -std=c++17 -M -x c++ "$h" 2>/dev/null | tr ' \\' '\n/' | grep -E '^src/|\.framework/' | grep -vE "^src/($2)(\.h$|/)" | sort -u)
  [ -z "$files" ] && return 0
  echo "$h: must not include:"
  echo "$files" | head -n 5
  return 1
}
check core "core" || failed=1
check city "core|city" || failed=1
check snapshot "core|snapshot" || failed=1
check net "core|snapshot|net" || failed=1
check platform "platform" || failed=1
for h in src/*.h; do
  case $h in src/core.h | src/city.h | src/snapshot.h | src/net.h | src/platform.h) ;; *) echo "$h: say in tests/headers.sh what it may include"; failed=1 ;; esac
done
[ $failed = 0 ] && echo "headers: ok"
exit $failed
