# Lets one full test run at a time use this computer, whichever worktree it is in: the network tests run in real time and fail when others take the processor.
# Sourced by run.sh, net.sh and compare.sh. A script started by one that has the lock does not wait for it.
# The system holds the lock for the open file 9, which the programs we start inherit. So it ends with the last of them, however they end, and none can be left behind.
# Without lockf, as in Git Bash on Windows, nothing waits: run one at a time there.
if [ -z "$GRIDLOCK_TEST_LOCK" ] && command -v lockf >/dev/null; then
  exec 9>>"${TMPDIR:-/tmp}/gridlock-tests.lock" || exit 1
  lockf -s -t 0 9
  got=$?
  if [ $got = 75 ]; then  # 75: somebody else has it
    echo "waiting: another test run is using this computer ($(tail -n 1 "${TMPDIR:-/tmp}/gridlock-tests.lock"))"
    while [ $got = 75 ]; do sleep 3; lockf -s -t 0 9; got=$?; done  # left to wait by itself, lockf keeps a whole processor core busy, and so disturbs the very run it waits for
  fi
  [ $got = 0 ] || echo "lockf does not work here ($got), so nothing waits: run one test at a time" >&2
  echo "$PWD, process $$" >"${TMPDIR:-/tmp}/gridlock-tests.lock"
  export GRIDLOCK_TEST_LOCK=$$
fi
