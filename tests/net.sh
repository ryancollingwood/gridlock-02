#!/bin/bash
# Several players over a network, all on this computer. Needs the harness that tests/run.sh has built.
#   tests/net.sh [release|asan|tsan]
# In New York the connection is good; in Melbourne five packets in a hundred get lost, all take 0.1 s each way, and the host leaves first.
# Beside them, "together" plays a paint job, a shared job and a race with two guests, and takes a picture: build/net-<kind>/together-goal.bmp
# Afterwards net_compare.py looks whether the guests saw what the host had. Under a sanitizer the clock runs too unevenly for that.
# net_busy.py watches how much of the computer is left meanwhile. If it was too busy to say, everything is played once more.
# If it is still too busy, that counts as failed: nothing has been shown.
# NET_BUSY_OK=1 is for a computer that these tests alone keep busy: what the guests saw is compared all the same, and counts.
# A busy computer makes the comparison fail rather than pass. But fewer pictures may have been compared than on a quiet one.
cd "$(dirname "$0")" || exit 1
. ./system.sh
kind=${1:-release}
if [ "$kind" = tsan ] && [ "$windows" = 1 ]; then
  echo "tests/net.sh: tsan is not supported on Windows" >&2
  exit 2
fi
bin=build/harness-$kind$exe
[ -x "$bin" ] || { echo "no $bin: run tests/run.sh $kind first" >&2; exit 2; }
. ./lock.sh
out=build/net-$kind
mkdir -p "$out"
go() {  # <name> <arguments of the harness>
  local name=$1
  shift
  NET_LOG=$out/$name.log "./$bin" "$@" >"$out/$name.txt" 2>&1 &
  names+=("$name")
  pids+=($!)
}
play() {  # sets failed, and busy if the computer was
  local port=$((28000 + RANDOM % 2000)) i c code idle
  rm -f "$out"/*.txt "$out"/*.log "$out"/*.bmp
  failed=0
  busy=0
  names=()
  pids=()
  if [ "$kind" = release ]; then
    $py net_busy.py watch "$out/busy.txt" 9>&- &  # without the lock, and it goes when we go
    watch=$!
    trap 'kill $watch 2>/dev/null' EXIT
  fi
  go ny-host host $port 50 2
  go ny-1 guest 1 $port 25
  go ny-2 guest 2 $port 25
  export NET_LOSS=.05 NET_DELAY=.1
  go mel-host host $((port + 1)) 45 2 melbourne
  export NET_GONE=1
  go mel-1 guest 1 $((port + 1)) 25 melbourne
  go mel-2 guest 2 $((port + 1)) 25 melbourne
  unset NET_LOSS NET_DELAY NET_GONE
  if [ "$kind" != tsan ]; then
    go menu menu $((port + 3))
    go chat chat $((port + 4))
    go rubbish-1 rubbish 1 15
    go rubbish-2 rubbish 2 15 melbourne
    for i in 0 1 2; do NET_LOSS=.05 go builders-$i builders $i $((port + 7)); done
    for i in 0 1 2 3; do NET_LOSS=.05 go town-$i town $i $((port + 9)); done
    go together-host together 0 $((port + 5))
    go together-1 together 1 $((port + 5))
    NET_SHOT=$out/together go together-2 together 2 $((port + 5))
  fi
  for i in "${!pids[@]}"; do
    wait "${pids[$i]}"
    code=$?
    if [ $code = 0 ]; then
      echo "ok    net ${names[$i]}"
    else
      failed=1
      [ $code -gt 2 ] && crashed=1  # that is no matter of speed
      echo "FAIL  net ${names[$i]}  (tests/$out/${names[$i]}.txt)"
      tail -n 30 "$out/${names[$i]}.txt"
    fi
  done
  if [ "$kind" != tsan ]; then  # all three have the same level in the end, and the same map
    for t in builders town; do
      if [ -s "$out/$t-0.log" ] && cmp "$out/$t-0.log" "$out/$t-1.log" && cmp "$out/$t-0.log" "$out/$t-2.log"; then
        echo "ok    net $t: everybody has the same"
      else
        failed=1
        echo "FAIL  net $t: they do not have the same in the end"
      fi
    done
  fi
  [ "$kind" = release ] || return
  kill $watch
  wait $watch 2>/dev/null
  idle=$($py net_busy.py judge "$out/busy.txt")
  if [ $? != 3 ]; then
    echo "      $idle"
  elif [ "$NET_BUSY_OK" = 1 ]; then
    echo "      computer was busy, counted all the same (NET_BUSY_OK=1): $idle"
  else
    busy=1
    echo "BUSY  net: computer too busy: $idle"
    return
  fi
  for c in ny mel; do
    if $py net_compare.py "$out/$c-host.log" "$out/$c-1.log" "$out/$c-2.log" >"$out/$c-compare.txt"; then
      echo "ok    net $c: the guests see what the host has"
    else
      failed=1
      echo "FAIL  net $c: the guests see something else"
      cat "$out/$c-compare.txt"
    fi
  done
}
crashed=0
play
if [ $busy = 1 ]; then
  echo "computer too busy ($(uptime 2>/dev/null | sed 's/.*load/load/')): once more"
  sleep 10
  play
  [ $busy = 1 ] && echo "FAIL  net: computer too busy twice. This shows nothing about the game: run tests/net.sh $kind again when it is quiet"
fi
[ $((failed + busy + crashed)) = 0 ]
