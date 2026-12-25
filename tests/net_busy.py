#!/usr/bin/env python3
"""Tells whether the computer had enough time for the network tests.

    net_busy.py watch <log>    writes down every quarter of a second how many processor cores were idle, until it is stopped
    net_busy.py judge <log>    ends with 3 when there was none for too much of the time, and with 0 otherwise

With an idle core left, whatever wants to run can do so at once. Late pictures alone do not show a busy computer:
the system lets the games go first, and it is the loading of the city beside them that waits."""
import ctypes
import os
import sys
import time

# Measured with 14 cores: 0.05 to 0.18 when quiet and with 3 to 5 other programs that never rest. With 7 and more it was 0.97 to 1 while others tested too, and
# the comparison began to fail; with 8 on an otherwise quiet computer it was 0.40.
TOO_MUCH = 0.3


def ticks():
    """What all cores together have spent idle, and in all, since the computer was started. The unit does not matter."""
    if sys.platform == "darwin":
        lib = ctypes.CDLL(None)
        v, n = (ctypes.c_uint32 * 4)(), ctypes.c_uint32(4)  # user, system, idle, nice
        if lib.host_statistics(port, 3, v, ctypes.byref(n)):  # HOST_CPU_LOAD_INFO
            raise OSError("host_statistics")
        return v[2], sum(v)
    if sys.platform == "win32" or sys.platform == "cygwin":
        idle, kernel, user = ctypes.c_uint64(), ctypes.c_uint64(), ctypes.c_uint64()
        if not ctypes.CDLL("kernel32.dll").GetSystemTimes(ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user)):
            raise OSError("GetSystemTimes")
        return idle.value, kernel.value + user.value  # the time in the kernel includes the idle time
    v = list(map(int, open("/proc/stat").readline().split()[1:9]))
    return v[3] + v[4], sum(v)


def watch(path):
    cores, first, last = os.cpu_count(), time.monotonic(), ticks()
    with open(path, "w") as log:
        while time.monotonic() - first < 900:  # nobody is to find it still running tomorrow
            time.sleep(0.25)
            now = ticks()
            spent = (now[1] - last[1]) % 2**32  # on a Mac the counters begin again after 32 bits
            if spent:
                print(f"{time.monotonic() - first:.2f} {(now[0] - last[0]) % 2**32 / spent * cores:.2f}", file=log, flush=True)
            last = now


def judge(path):
    try:
        idle = [float(line.split()[1]) for line in open(path) if len(line.split()) == 2]
    except OSError:
        idle = []
    if len(idle) < 20:
        print("nobody knows whether the computer was busy")
        return 0
    none = sum(n < 1 for n in idle) / len(idle)
    print(f"no core was idle for {none:.0%} of the time, and {sum(idle) / len(idle):.1f} of {os.cpu_count()} in the mean")
    return 3 if none > TOO_MUCH else 0


port = ctypes.CDLL(None).mach_host_self() if sys.platform == "darwin" else 0
if sys.argv[1] == "watch":
    watch(sys.argv[2])
else:
    sys.exit(judge(sys.argv[2]))
