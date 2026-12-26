#!/usr/bin/env python3
"""Automated gameplay test suite for the Android build of GRIDLOCK '02.

Requires an APK built with the opt-in test hook:
    cd android && gradle assembleDebug -PglTalk=1 -PtestHook=1

Drives the running app through adb (real OS taps/swipes/keys) and the test
hook's multi-touch command file, verifies telemetry state, saves screenshots
to tests/build/android/, and checks logcat and files/log.txt for errors.
"""
import argparse
import math
import os
import pathlib
import re
import signal
import subprocess
import sys
import time
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
PKG = "game.gridlock02"
ACTIVITY = f"{PKG}/.GameActivity"
DEFAULT_APK = ROOT / "android/app/build/outputs/apk/debug/app-debug.apk"
SHOT_DIR = ROOT / "tests/build/android"
HOOK_MARK = b"chart_mag_to="  # a line that only src/24_test_hook.inc writes
BAD_LOG = ("FATAL EXCEPTION", "SIGSEGV", "SIGABRT", "compile error", "link error", "no framebuffer with several samples")
BAD_APP = re.compile(r"(shader|link) \S+ failed")  # what src/02_render/04_shader_programs.inc says
# Logcat is that of the whole device, so there only what names the game counts.
BAD_LOGCAT = re.compile(rf"ANR in {re.escape(PKG)}|Process: {re.escape(PKG)}\b|Fatal signal .*\({re.escape(PKG)}\)|>>> {re.escape(PKG)} <<<")


class TestFailure(RuntimeError):
  pass


def run(cmd, check=True, capture=True, input_bytes=None, timeout=60):
  what = " ".join(cmd)
  try:
    r = subprocess.run(
        cmd,
        stdout=subprocess.PIPE if capture else None,
        stderr=subprocess.PIPE if capture else None,
        input=input_bytes,
        timeout=timeout,
    )
  except subprocess.TimeoutExpired:
    raise TestFailure(f"no answer within {timeout} s: {what}")
  except FileNotFoundError:
    raise TestFailure(f"not found: {cmd[0]}")
  if check and r.returncode != 0:
    said = ((r.stderr or b"") + (r.stdout or b"")).decode("utf-8", errors="replace").strip()
    raise TestFailure(f"exit code {r.returncode}: {what}\n{said}")
  return r


class AndroidRunner:
  def __init__(self, args):
    self.args = args
    self.emu_proc = None
    self.screen_w = 0
    self.screen_h = 0
    self.serial = None
    self.shots = []
    self.logs = []
    self.launched = False
    self.stick = [0.16, 0.72]  # where its middle is; the app says so

  def adb(self, *parts, check=True, capture=True, input_bytes=None, timeout=60):
    cmd = ["adb"]
    if self.serial:
      cmd += ["-s", self.serial]
    cmd += list(parts)
    return run(cmd, check=check, capture=capture, input_bytes=input_bytes, timeout=timeout)

  def shell(self, *parts, check=True):
    r = self.adb("shell", *parts, check=check)
    return r.stdout.decode("utf-8", errors="replace").strip()

  def attached_devices(self):
    r = run(["adb", "devices"], check=True)
    devs = []
    for line in r.stdout.decode("utf-8", errors="replace").splitlines()[1:]:
      parts = line.split()
      if len(parts) >= 2 and parts[1] == "device":
        devs.append(parts[0])
    return devs

  def ensure_device(self):
    devs = self.attached_devices()
    if self.args.serial and self.args.serial not in devs:
      raise TestFailure(f"{self.args.serial} is not ready. `adb devices` has: {', '.join(devs) or 'none'}")
    if len(devs) > 1 and not self.args.serial:
      raise TestFailure(f"several devices are attached, so say which with --serial: {', '.join(devs)}")
    if devs:
      self.serial = self.args.serial or devs[0]
      print(f"[device] using attached device {self.serial}")
    else:
      sdk = os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT") or "/opt/homebrew/share/android-commandlinetools"
      emu_bin = pathlib.Path(sdk) / "emulator/emulator"
      if not emu_bin.exists():
        raise TestFailure(f"emulator binary not found at {emu_bin}")
      cmd = [str(emu_bin), "-avd", self.args.avd, "-gpu", self.args.gpu, "-no-audio", "-no-snapshot-save"]
      if self.args.gpu == "host":
        cmd += ["-feature", "GuestAngle"]
      if self.args.headless:
        cmd.append("-no-window")
      print(f"[device] starting emulator: {' '.join(cmd)}")
      log_path = SHOT_DIR / "emulator.log"
      SHOT_DIR.mkdir(parents=True, exist_ok=True)
      self.emu_log = open(log_path, "wb")
      self.emu_proc = subprocess.Popen(cmd, stdout=self.emu_log, stderr=subprocess.STDOUT)
      deadline = time.time() + 180
      while time.time() < deadline:
        if self.emu_proc.poll() is not None:
          raise TestFailure(f"emulator exited early with code {self.emu_proc.returncode}; see {log_path}")
        devs = [d for d in self.attached_devices() if d.startswith("emulator-")]  # not a phone plugged in meanwhile
        if devs:
          self.serial = devs[0]
          break
        time.sleep(1.5)
      if not self.serial:
        raise TestFailure("timed out waiting for emulator to appear in adb devices")

    print("[device] waiting for boot completion...")
    deadline = time.time() + 180
    while time.time() < deadline:
      r = self.shell("getprop sys.boot_completed", check=False)
      if r == "1":
        break
      time.sleep(1.5)
    else:
      raise TestFailure("timed out waiting for sys.boot_completed=1")

    abi = self.shell("getprop ro.product.cpu.abi")
    if "arm64-v8a" not in abi:
      raise TestFailure(f"unsupported ABI '{abi}'; GRIDLOCK '02 requires arm64-v8a")
    self.refresh_screen_size()
    print(f"[device] ready ({abi}, landscape {self.screen_w}x{self.screen_h})")

  def is_emulator(self):
    return "1" in (self.shell("getprop ro.boot.qemu", check=False), self.shell("getprop ro.kernel.qemu", check=False))

  def wake(self):
    self.shell("wm dismiss-keyguard", check=False)
    self.shell("input keyevent 82", check=False)
    if self.is_emulator():  # a setting that stays: not on somebody's phone
      self.shell("settings put secure immersive_mode_confirmations confirmed", check=False)

  def refresh_screen_size(self):
    out = self.shell("wm size", check=False)
    m = re.search(r"Override size:\s*(\d+)x(\d+)", out) or re.search(r"Physical size:\s*(\d+)x(\d+)", out)
    if not m:
      out2 = self.shell("dumpsys window displays", check=False)
      m = re.search(r"cur=(\d+)x(\d+)", out2)
    if not m:
      raise TestFailure(f"could not determine screen size from wm size: {out}")
    a, b = int(m.group(1)), int(m.group(2))
    self.screen_w, self.screen_h = max(a, b), min(a, b)

  def stop_emulator(self):
    if self.emu_proc is not None and not self.args.keep_emulator:
      print("[device] stopping emulator...")
      try:
        if self.serial:
          self.adb("emu", "kill", check=False, timeout=15)
      except TestFailure as e:
        print(f"[device] {e}")
      try:
        self.emu_proc.wait(timeout=15)
      except subprocess.TimeoutExpired:
        self.emu_proc.kill()
      self.emu_log.close()

  def read_state(self):
    r = self.adb("shell", f"run-as {PKG} cat files/test_state.txt", check=False)
    if r.returncode != 0:
      return None
    text = r.stdout.decode("utf-8", errors="replace").strip()
    if not text:
      return None
    st = {"spots": [], "pads": []}
    for line in text.splitlines():
      if "=" not in line:
        continue
      k, v = line.split("=", 1)
      if k == "spot":
        coords, label = v.split("|", 1)
        x, y = coords.split()
        st["spots"].append((float(x), float(y), label))
      elif k == "pad":
        coords, label = v.split("|", 1)
        x, y = coords.split()
        st["pads"].append((float(x), float(y), label))
      elif k in ("ready", "frame", "gl_err", "sane_count", "veh", "weapon", "dead", "busted", "ride_ready", "sk8_st", "stolen", "touch_on", "active_fingers", "cash", "sk8_score", "sk8_best", "menu_size", "pin"):
        st[k] = int(v)
      elif k in ("fps", "chart_mag", "chart_mag_to", "speed", "yaw", "cam_yaw", "hp", "armor", "heat", "secs", "board_yaw"):
        st[k] = float(v)
      elif k in ("pos", "way", "win", "near_car", "stick"):
        st[k] = [float(x) for x in v.split()]
      else:
        st[k] = v
    self.stick = st.get("stick", self.stick)
    return st

  def state(self):
    return self.wait_for(lambda s: "mode" in s, 5, "the state of the game")

  def wait_for(self, pred, timeout, desc):
    deadline = time.time() + timeout
    last = None
    while time.time() < deadline:
      st = self.read_state()
      if st is not None:
        last = st
        if pred(st):
          return st
      time.sleep(0.2)
    raise TestFailure(f"timed out after {timeout:.1f}s waiting for {desc}; last state={last}")

  def on_stick(self, *points):
    """The commands below think of the stick at 0.16 0.72. It has a fixed place, which the player may change."""
    dx, dy = self.stick[0] - 0.16, self.stick[1] - 0.72
    return [q + (dy if i % 2 else dx) for i, q in enumerate(points)]

  def send_cmd(self, *lines):
    lines = list(lines)
    for i, line in enumerate(lines):
      if line.startswith("hold 0 "):  # the finger on the stick
        w = line.split()
        lines[i] = " ".join(w[:2] + [f"{q:.4f}" for q in self.on_stick(*map(float, w[2:6]))] + w[6:])
    payload = ("\n".join(lines) + "\n").encode("utf-8")
    self.adb("shell", f"run-as {PKG} sh -c 'cat > files/test_cmd.tmp && mv files/test_cmd.tmp files/test_cmd.txt'", input_bytes=payload)

  def tap_norm(self, nx, ny):
    px = int(round(max(0.0, min(1.0, nx)) * self.screen_w))
    py = int(round(max(0.0, min(1.0, ny)) * self.screen_h))
    self.shell(f"input tap {px} {py}")

  def swipe_norm(self, nx0, ny0, nx1, ny1, ms):
    x0 = int(round(max(0.0, min(1.0, nx0)) * self.screen_w))
    y0 = int(round(max(0.0, min(1.0, ny0)) * self.screen_h))
    x1 = int(round(max(0.0, min(1.0, nx1)) * self.screen_w))
    y1 = int(round(max(0.0, min(1.0, ny1)) * self.screen_h))
    self.shell(f"input swipe {x0} {y0} {x1} {y1} {int(ms)}")

  def shot(self, name):
    SHOT_DIR.mkdir(parents=True, exist_ok=True)
    path = SHOT_DIR / f"{name}.png"
    r = self.adb("exec-out", "screencap", "-p", check=True)
    if not r.stdout.startswith(b"\x89PNG"):
      raise TestFailure(f"screenshot {name} did not return PNG data")
    path.write_bytes(r.stdout)
    self.shots.append(path)
    print(f"[shot] {path}")

  @staticmethod
  def find_spot(st, label):
    for x, y, l in st.get("spots", []):
      if l == label:
        return x, y
    return None

  @staticmethod
  def find_pad(st, label):
    for x, y, l in st.get("pads", []):
      if l == label:
        return x, y
    return None

  def wait_spot(self, label, timeout=15):
    st = self.wait_for(lambda s: self.find_spot(s, label) is not None, timeout, f"spot '{label}'")
    return self.find_spot(st, label), st

  def wait_pad(self, label, timeout=10):
    st = self.wait_for(lambda s: self.find_pad(s, label) is not None, timeout, f"pad '{label}'")
    return self.find_pad(st, label), st

  def check_health(self, st, label):
    if st.get("gl_err", 0) != 0:
      raise TestFailure(f"{label}: gl_err={st['gl_err']}")
    if st.get("sane_count", 0) != 0:
      raise TestFailure(f"{label}: sane_count={st['sane_count']}")

  def read_save(self, name):
    r = self.adb("shell", f"run-as {PKG} cat files/{name}", check=False)
    if r.returncode != 0:
      return None
    return r.stdout.decode("utf-8", errors="replace")

  def steer_toward(self, dx, dz, cam_yaw, ms=500, strong=True):
    fwd = dx * math.cos(cam_yaw) + dz * math.sin(cam_yaw)
    right = -dx * math.sin(cam_yaw) + dz * math.cos(cam_yaw)
    mag = math.hypot(fwd, right)
    if mag < 1e-4:
      return
    sx = right / mag
    sy = -fwd / mag
    # Push far enough beyond R0 to sprint on foot when strong=True.
    radius_y = 0.22 if strong else 0.14
    radius_x = radius_y * (self.screen_h / max(1, self.screen_w))
    x0, y0 = 0.16, 0.72
    x1 = max(0.02, min(0.38, x0 + sx * radius_x))
    y1 = max(0.35, min(0.95, y0 + sy * radius_y))
    self.send_cmd(f"hold 0 {x0:.4f} {y0:.4f} {x1:.4f} {y1:.4f} {ms}")

  @staticmethod
  def check_hook(apk):
    """The normal app has the same file name, and would only let the test wait in vain."""
    try:
      with zipfile.ZipFile(apk) as z:
        found = HOOK_MARK in z.read("lib/arm64-v8a/libmain.so")
    except (zipfile.BadZipFile, KeyError) as e:
      raise TestFailure(f"{apk} is not an app of GRIDLOCK '02 for arm64-v8a: {e}")
    if not found:
      raise TestFailure(f"{apk} was built without the test hook. Build it with: cd android && gradle assembleDebug -PglTalk=1 -PtestHook=1")

  def keep_log(self, label):
    """The game begins files/log.txt anew whenever it starts, so this has to be called before each new start."""
    r = self.adb("shell", f"run-as {PKG} cat files/log.txt", check=False)
    text = r.stdout.decode("utf-8", errors="replace")
    if r.returncode != 0:
      raise TestFailure(f"cannot read files/log.txt of {label}: {text.strip()}")
    self.logs.append((label, text))
    SHOT_DIR.mkdir(parents=True, exist_ok=True)
    (SHOT_DIR / "app_stderr.log").write_text("".join(f"== {l}\n{t}" for l, t in self.logs), encoding="utf-8")
    self.check_text(f"files/log.txt of {label}", text)

  @staticmethod
  def check_text(name, text):
    for pat in BAD_LOG:
      if pat.lower() in text.lower():
        raise TestFailure(f"found '{pat}' in {name}; see {SHOT_DIR}")
    bad = BAD_APP.search(text)
    if bad:
      raise TestFailure(f"found '{bad.group(0)}' in {name}; see {SHOT_DIR}")

  def may_wipe(self):
    """The test deletes the app's data. On a real device that may be somebody's saved game, so ask first."""
    if self.args.wipe or self.is_emulator():
      return
    r = self.adb("shell", "pm list packages", check=False)
    packages = r.stdout.decode("utf-8", errors="replace").split()
    if r.returncode == 0 and "package:android" in packages and f"package:{PKG}" not in packages:
      return
    print(f"{self.serial} is not an emulator, and GRIDLOCK '02 may be installed on it. This test deletes its saved games.")
    answer = ""
    if sys.stdin.isatty():
      try:
        answer = input("Type 'delete' to go on: ")
      except EOFError:
        pass
    if answer.strip() != "delete":
      raise TestFailure("nothing was installed or deleted. Use an emulator, or --wipe if the saved games on this device may go")

  def run_tests(self):
    apk = pathlib.Path(self.args.apk)
    if not apk.exists():
      raise TestFailure(f"APK not found: {apk}")
    self.check_hook(apk)
    self.may_wipe()
    self.clear_results()
    self.wake()

    print(f"[install] {apk}")
    self.adb("install", "-r", str(apk), capture=False, timeout=600)
    self.shell(f"pm clear {PKG}")
    self.adb("logcat", "-c", check=False)

    print("[launch] starting GameActivity (New York)")
    self.launched = True
    self.shell(f"am start -n {ACTIVITY}")
    st = self.wait_for(lambda s: s.get("ready") == 1 and s.get("mode") == "TITLE" and s.get("city") == "newyork" and len(s.get("spots", [])) >= 4, 60, "NY title ready")
    self.check_health(st, "NY title")
    spot_labels = [l for _, _, l in st["spots"]]
    print(f"[ok] NY title ready: {st['win']} fps={st['fps']} spots={spot_labels}")
    for required in ("PLAY", "CONTROLS", "OPTIONS", "FLY TO MELBOURNE"):
      if required not in spot_labels:
        raise TestFailure(f"missing title spot '{required}'; got {spot_labels}")
    for forbidden in ("MULTIPLAYER", "LEVELS"):
      if forbidden in spot_labels:
        raise TestFailure(f"Android title must not contain '{forbidden}'; got {spot_labels}")
    time.sleep(1.5)  # let title logo and menu finish fading in
    self.shot("01_title_ny")

    # 1. Menu navigation with real Android taps
    print("[test] title menu navigation (OPTIONS -> BACK -> PLAY)")
    ox, oy = self.find_spot(st, "OPTIONS")
    self.tap_norm(ox, oy)
    st = self.wait_for(lambda s: s.get("page") == "OPTIONS", 10, "OPTIONS page")
    if st["menu_size"] != 100:
      raise TestFailure(f"expected the menus at 100%, got {st['menu_size']}")
    time.sleep(0.4)
    self.shot("08_options")
    # another entry on the left opens at once, without going back
    (cx, cy), _ = self.wait_spot("CONTROLS")
    self.tap_norm(cx, cy)
    st = self.wait_for(lambda s: s.get("page") == "KEYS", 10, "CONTROLS straight from OPTIONS")
    time.sleep(0.4)
    self.shot("09_controls")
    # the stick and a button are put elsewhere
    (cx, cy), _ = self.wait_spot("OPTIONS")
    self.tap_norm(cx, cy)
    (cx, cy), _ = self.wait_spot("TOUCH CONTROLS")
    self.tap_norm(cx, cy)
    self.wait_for(lambda s: s.get("page") == "MOVE", 10, "page for moving the controls")
    (jx, jy), st = self.wait_pad("JUMP")
    sx, sy = st["stick"]
    self.swipe_norm(sx, sy, sx + 0.03, sy - 0.04, 700)
    self.swipe_norm(jx, jy, jx - 0.02, jy + 0.02, 700)
    st = self.wait_for(lambda s: abs(s["stick"][0] - sx) > 0.02 and abs(self.find_pad(s, "JUMP")[0] - jx) > 0.01, 5, "stick and JUMP moved")
    moved_stick, moved_jump = st["stick"], self.find_pad(st, "JUMP")
    self.shot("10_moving")
    (cx, cy), _ = self.wait_pad("DONE")
    self.tap_norm(cx, cy)
    self.wait_for(lambda s: s.get("page") == "OPTIONS", 10, "OPTIONS after DONE")
    print(f"[ok] controls moved: stick {sx:.3f} {sy:.3f} -> {moved_stick[0]:.3f} {moved_stick[1]:.3f}")
    self.shell("input keyevent KEYCODE_BACK")
    st = self.wait_for(lambda s: s.get("page") == "HOME", 10, "HOME page after back")

    (px, py), _ = self.wait_spot("PLAY")
    self.tap_norm(px, py)
    st = self.wait_for(lambda s: s.get("mode") == "PLAY", 30, "NY PLAY mode")
    time.sleep(0.8)
    st = self.state()
    self.check_health(st, "NY play start")
    print(f"[ok] NY playing: hero_mode={st['hero_mode']} pos={st['pos']} pads={[l for _, _, l in st['pads']]}")

    # If starting on the skateboard, step off first so on-foot is explicitly tested.
    if st["hero_mode"] == "BOARD":
      (ox, oy), _ = self.wait_pad("OFF")
      self.tap_norm(ox, oy)
      st = self.wait_for(lambda s: s.get("hero_mode") == "FOOT", 10, "step off board to FOOT")
      time.sleep(0.4)
    self.shot("02_ny_foot")

    # 2. On-foot movement, jump, punch, camera drag
    print("[test] NY on-foot walking, jumping, punching, camera drag")
    way0_start = st["way"][0]
    yaw_start = st["cam_yaw"]
    # Real OS swipe on left thumbstick to move forward
    self.swipe_norm(*self.on_stick(0.16, 0.72, 0.16, 0.44), 1000)
    # Multi-frame hook stick hold for sustained walking/sprinting
    self.send_cmd("hold 0 0.16 0.72 0.16 0.40 1600")
    time.sleep(1.8)
    (jx, jy), _ = self.wait_pad("JUMP")
    if math.dist((jx, jy), moved_jump) > 0.005:
      raise TestFailure(f"JUMP was put at {moved_jump} and is at {jx:.3f} {jy:.3f}")
    self.tap_norm(jx, jy)
    time.sleep(0.3)
    (fx, fy), _ = self.wait_pad("PUNCH")
    self.tap_norm(fx, fy)
    time.sleep(0.2)
    # Real OS swipe on upper-right area to rotate camera
    self.swipe_norm(0.68, 0.42, 0.48, 0.42, 400)
    time.sleep(0.4)
    st = self.state()
    self.check_health(st, "NY foot")
    walked = st["way"][0] - way0_start
    yaw_delta = abs(st["cam_yaw"] - yaw_start)
    print(f"[ok] NY foot: walked={walked:.2f}m yaw_delta={yaw_delta:.3f} hp={st['hp']:.2f} fps={st['fps']:.1f}")
    if walked < 4.0:
      raise TestFailure(f"expected on-foot movement > 4m, got {walked:.2f}m")
    if yaw_delta < 0.05:
      raise TestFailure(f"expected camera yaw change > 0.05 rad, got {yaw_delta:.3f}")
    if st["hp"] <= 0:
      raise TestFailure("player died during basic walking test")

    # 3. Skateboarding & tricks
    print("[test] NY skateboarding and multi-touch tricks")
    (bx, by), _ = self.wait_pad("BOARD")
    self.tap_norm(bx, by)
    st = self.wait_for(lambda s: s.get("hero_mode") == "BOARD", 10, "BOARD mode")
    way1_start = st["way"][1]
    ox, oy = self.find_pad(st, "OLLIE")
    kx, ky = self.find_pad(st, "KICK")
    self.send_cmd("hold 0 0.16 0.72 0.16 0.46 2400")
    time.sleep(0.9)
    self.send_cmd(f"hold 1 {ox:.4f} {oy:.4f} {ox:.4f} {oy:.4f} 320")
    time.sleep(0.42)
    self.send_cmd(f"hold 2 {kx:.4f} {ky:.4f} {kx:.4f} {ky:.4f} 200")
    time.sleep(0.18)
    self.shot("03_ny_board")
    time.sleep(1.1)
    st = self.state()
    self.check_health(st, "NY board")
    skated = st["way"][1] - way1_start
    print(f"[ok] NY board: skated={skated:.2f}m sk8_score={st['sk8_score']} sk8_st={st['sk8_st']}")
    if skated < 4.0:
      raise TestFailure(f"expected skateboard movement > 4m, got {skated:.2f}m")

    # A little to the side turns the board a little, all the way a lot
    turned = []
    for x in (0.182, 0.232):
      self.send_cmd("clear")
      time.sleep(0.5)
      a = self.state()["board_yaw"]
      self.send_cmd(f"hold 0 0.16 0.72 {x} 0.72 500")
      time.sleep(0.8)
      b = self.state()["board_yaw"]
      turned.append(abs(math.remainder(b - a, 2 * math.pi)))
    print(f"[ok] NY fine steering: {turned[0]:.3f} and {turned[1]:.3f} rad")
    if not 0.01 < turned[0] < turned[1] * 0.6:
      raise TestFailure(f"expected a small and a large turn, got {turned}")

    # 4. Car stealing & driving
    print("[test] NY walking to nearest car, stealing, and driving")
    (fx, fy), _ = self.wait_pad("OFF")
    self.tap_norm(fx, fy)
    st = self.wait_for(lambda s: s.get("hero_mode") == "FOOT", 10, "FOOT before car")
    found_car = False
    for attempt in range(28):
      st = self.state()
      if st.get("ride_ready") == 1 and self.find_pad(st, "RIDE") is not None:
        found_car = True
        break
      nc = st.get("near_car")
      if not nc:
        time.sleep(0.3)
        continue
      dist, dx, dz, kind = nc
      dur = 450 if dist < 8 else 800
      self.steer_toward(dx, dz, st["cam_yaw"], ms=dur, strong=dist > 6)
      time.sleep(dur / 1000.0 + 0.12)
    if not found_car:
      st = self.state()
      raise TestFailure(f"could not reach enterable car within 28 bursts; near_car={st.get('near_car')} ride_ready={st.get('ride_ready')}")

    (rx, ry), st = self.wait_pad("RIDE", timeout=5)
    stolen_before = st["stolen"]
    self.tap_norm(rx, ry)
    st = self.wait_for(lambda s: s.get("hero_mode") in ("CAR", "BIKE"), 10, "CAR or BIKE mode after tapping RIDE")
    # Tally::step processes EV_ENTER one tick after Player pushes it into gEvents.
    st = self.wait_for(lambda s: s.get("stolen", 0) >= stolen_before + 1, 3, "stolen count increment")
    self.check_health(st, "NY vehicle entered")
    veh_mode = st["hero_mode"]
    print(f"[ok] NY vehicle entered: mode={veh_mode} veh={st['veh']} stolen={st['stolen']} (was {stolen_before})")
    self.shot("04_ny_car")

    way_ride_start = st["way"][2] + st["way"][3]
    gas_pad = self.find_pad(st, "GAS")
    peak_speed = 0.0
    if gas_pad is not None:
      gx, gy = gas_pad
      dx_pad, dy_pad = self.find_pad(st, "BRAKE")
      hx, hy = self.find_pad(st, "HORN") or (0.0, 0.0)
      self.send_cmd(
          "hold 0 0.16 0.72 0.162 0.50 2200",  # forwards on the stick is gas
      )
      deadline = time.time() + 2.3
      horned = False
      while time.time() < deadline:
        s = self.read_state()
        if s:
          peak_speed = max(peak_speed, s["speed"])
          if not horned and hx > 0 and time.time() > deadline - 1.4:
            horned = True
            self.send_cmd(f"hold 2 {hx:.4f} {hy:.4f} {hx:.4f} {hy:.4f} 250")
        time.sleep(0.15)
      fast = self.state()["speed"]
      for _ in range(3):  # something may have stood in the way: back off, turn, and try again
        if fast > 3:
          break
        self.send_cmd("hold 0 0.16 0.72 0.20 0.92 1500")
        time.sleep(1.7)
        self.send_cmd("hold 0 0.16 0.72 0.162 0.50 1600")
        time.sleep(1.4)
        fast = self.state()["speed"]
      if fast <= 3:
        raise TestFailure(f"the stick could not be tried as a brake: only {fast:.1f} m/s")
      self.send_cmd("hold 0 0.16 0.72 0.16 0.92 400")  # and backwards the brake
      time.sleep(0.55)
      slow = self.state()["speed"]
      if slow > fast * 0.8:
        raise TestFailure(f"expected the stick to brake, got {fast:.1f} -> {slow:.1f} m/s")
      print(f"[ok] stick: gas to {peak_speed:.1f} m/s, brake {fast:.1f} -> {slow:.1f} m/s")
      # the buttons still work beside it
      self.send_cmd(f"hold 1 {gx:.4f} {gy:.4f} {gx:.4f} {gy:.4f} 900", "hold 0 0.16 0.72 0.20 0.72 500")
      time.sleep(1.0)
      self.send_cmd(f"hold 1 {dx_pad:.4f} {dy_pad:.4f} {dx_pad:.4f} {dy_pad:.4f} 600")
      time.sleep(0.75)
      exit_pad = "OUT"
    else:
      # BMX uses stick forward to pedal and OFF to dismount.
      self.send_cmd("hold 0 0.16 0.72 0.16 0.42 2200")
      deadline = time.time() + 2.3
      while time.time() < deadline:
        s = self.read_state()
        if s:
          peak_speed = max(peak_speed, s["speed"])
        time.sleep(0.15)
      exit_pad = "OFF"
    st = self.state()
    self.check_health(st, "NY driving")
    driven = (st["way"][2] + st["way"][3]) - way_ride_start
    print(f"[ok] NY drive ({veh_mode}): driven={driven:.2f}m peak_speed={peak_speed:.2f}m/s")
    if driven < 8.0 or peak_speed < 3.5:
      raise TestFailure(f"expected driving > 8m and peak_speed > 3.5 m/s, got {driven:.2f}m, {peak_speed:.2f}m/s")

    (ox, oy), _ = self.wait_pad(exit_pad)
    self.tap_norm(ox, oy)
    st = self.wait_for(lambda s: s.get("hero_mode") == "FOOT", 10, "FOOT after exiting vehicle")

    # 5. Map & two-finger pinch zoom
    print("[test] NY in-game map and two-finger pinch zoom")
    (mx, my), _ = self.wait_pad("MAP")
    self.tap_norm(mx, my)
    st = self.wait_for(lambda s: s.get("mode") == "PAUSE" and s.get("page") == "CHART", 10, "CHART open")
    time.sleep(0.5)
    st = self.state()
    mag_before = st["chart_mag"]
    self.send_cmd(
        "slide 1 0.45 0.50 0.25 0.50 550",
        "slide 2 0.55 0.50 0.75 0.50 550",
    )
    time.sleep(1.0)
    st = self.state()
    mag_after = st["chart_mag"]
    print(f"[ok] NY map pinch: mag {mag_before:.4f} -> {mag_after:.4f}")
    if abs(mag_after - mag_before) < 0.05:
      raise TestFailure(f"expected map zoom to change on pinch, got {mag_before:.4f} -> {mag_after:.4f}")
    if st["pin"]:
      raise TestFailure("a pinch has set a pin")
    for _ in range(6):
      self.send_cmd("slide 1 0.45 0.50 0.15 0.50 400", "slide 2 0.55 0.50 0.75 0.50 400")
      time.sleep(0.7)
    st = self.state()
    feet = 720 * st["win"][0] / st["win"][1] / st["chart_mag_to"] / 0.3048
    print(f"[ok] NY map as close as it goes: {feet:.0f} feet across")
    if abs(feet - 300) > 5:
      raise TestFailure(f"expected 300 feet across the screen, got {feet:.0f}")
    self.tap_norm(0.40, 0.55)
    st = self.wait_for(lambda s: s.get("pin") == 1, 5, "a tap sets a pin")
    self.shot("05_ny_map")
    (cx, cy), _ = self.wait_pad("CLEAR PIN")
    self.tap_norm(cx, cy)
    self.wait_for(lambda s: s.get("pin") == 0, 5, "CLEAR PIN removes it")
    print("[ok] NY map: pin set and cleared")
    (cx, cy), _ = self.wait_pad("CLOSE")
    self.tap_norm(cx, cy)
    st = self.wait_for(lambda s: s.get("mode") == "PLAY", 10, "back to PLAY from map")

    # 6. Cinematic Replay
    print("[test] NY cinematic replay")
    (tx, ty), _ = self.wait_pad("TAPE")
    self.tap_norm(tx, ty)
    st = self.wait_for(lambda s: s.get("mode") == "REPLAY", 10, "REPLAY mode")
    time.sleep(0.5)
    angle = self.find_pad(st, "ANGLE")
    if angle:
      self.tap_norm(angle[0], angle[1])
      time.sleep(0.4)
    self.shot("06_ny_replay")
    (bx, by), _ = self.wait_pad("BACK")
    self.tap_norm(bx, by)
    st = self.wait_for(lambda s: s.get("mode") == "PLAY", 10, "back to PLAY from replay")
    self.check_health(st, "NY replay")
    print("[ok] NY replay entered, switched angle, and exited")

    # 7. Pause, background save, force-stop & reload
    print("[test] pause, background save, force-stop reload")
    (px, py), _ = self.wait_pad("PAUSE")
    self.tap_norm(px, py)
    self.wait_for(lambda s: s.get("mode") == "PAUSE" and s.get("page") == "HOME", 10, "PAUSE menu")
    self.shell("input keyevent KEYCODE_HOME")
    time.sleep(2.2)
    save_txt = self.read_save("save.txt")
    if not save_txt or "seconds" not in save_txt or "meters" not in save_txt:
      raise TestFailure(f"save.txt missing or incomplete after backgrounding: {save_txt!r}")
    m_sec = re.search(r"^seconds\s+([\d.]+)", save_txt, re.M)
    if not m_sec or float(m_sec.group(1)) <= 0:
      raise TestFailure(f"expected non-zero seconds in save.txt: {save_txt!r}")
    print(f"[ok] NY save.txt persisted (seconds={m_sec.group(1)})")

    self.keep_log("New York, first start")
    self.shell(f"am force-stop {PKG}")
    time.sleep(0.8)
    self.shell(f"am start -n {ACTIVITY}")
    st = self.wait_for(lambda s: s.get("ready") == 1 and s.get("mode") == "TITLE" and s.get("city") == "newyork" and len(s.get("spots", [])) >= 4, 60, "NY relaunch title")
    self.check_health(st, "NY relaunch")
    if self.find_spot(st, "CONTINUE") is None:
      raise TestFailure(f"expected CONTINUE on title after force-stop reload; spots={[l for _, _, l in st['spots']]}")
    print("[ok] CONTINUE shown after force-stop reload")

    # 8. Fly to Melbourne & Melbourne gameplay
    print("[test] flying to Melbourne")
    (mx, my), _ = self.wait_spot("FLY TO MELBOURNE")
    self.keep_log("New York, second start")
    self.tap_norm(mx, my)
    st = self.wait_for(lambda s: s.get("ready") == 1 and s.get("mode") == "TITLE" and s.get("city") == "melbourne" and len(s.get("spots", [])) >= 4, 90, "Melbourne title ready")
    self.check_health(st, "Melbourne title")
    print(f"[ok] Melbourne title ready: fps={st['fps']}")

    (px, py), _ = self.wait_spot("PLAY")
    self.tap_norm(px, py)
    st = self.wait_for(lambda s: s.get("mode") == "PLAY" and s.get("city") == "melbourne", 30, "Melbourne PLAY mode")
    if math.dist(st["stick"], moved_stick) > 0.005:
      raise TestFailure(f"the stick was put at {moved_stick} and is at {st['stick']} after the restart")
    print("[ok] the stick is where it was put, after a restart and in the other city")
    time.sleep(0.8)
    st = self.state()
    if st["hero_mode"] == "BOARD":
      (ox, oy), _ = self.wait_pad("OFF")
      self.tap_norm(ox, oy)
      st = self.wait_for(lambda s: s.get("hero_mode") == "FOOT", 10, "Melbourne FOOT")
    (jx, jy), _ = self.wait_pad("JUMP")
    if math.dist((jx, jy), moved_jump) > 0.005:
      raise TestFailure(f"JUMP was put at {moved_jump} and is at {jx:.3f} {jy:.3f} after the restart")
    mel_w0 = st["way"][0]
    self.send_cmd("hold 0 0.16 0.72 0.16 0.40 1400")
    time.sleep(1.6)
    (bx, by), _ = self.wait_pad("BOARD")
    self.tap_norm(bx, by)
    st = self.wait_for(lambda s: s.get("hero_mode") == "BOARD", 10, "Melbourne BOARD")
    mel_w1 = st["way"][1]
    self.send_cmd("hold 0 0.16 0.72 0.16 0.44 1600")
    time.sleep(1.0)
    self.shot("07_melbourne")
    time.sleep(0.8)
    st = self.state()
    self.check_health(st, "Melbourne gameplay")
    mw, ms = st["way"][0] - mel_w0, st["way"][1] - mel_w1
    print(f"[ok] Melbourne gameplay: walked={mw:.2f}m skated={ms:.2f}m fps={st['fps']:.1f}")
    if mw < 3.0 or ms < 3.0:
      raise TestFailure(f"expected Melbourne movement > 3m foot and board, got {mw:.2f}m, {ms:.2f}m")

    (px, py), _ = self.wait_pad("PAUSE")
    self.tap_norm(px, py)
    self.wait_for(lambda s: s.get("mode") == "PAUSE" and s.get("page") == "HOME", 10, "Melbourne PAUSE")
    self.shell("input keyevent KEYCODE_HOME")
    time.sleep(2.2)
    mel_save = self.read_save("melbourne.txt")
    city_txt = self.read_save("city.txt")
    if not mel_save or "melbourne" not in (city_txt or ""):
      raise TestFailure(f"Melbourne save/city.txt missing: melbourne={bool(mel_save)} city.txt={city_txt!r}")
    print("[ok] Melbourne save (melbourne.txt) and city.txt persisted")

    # The state file stays as it was while the game is out of sight, so wait for new pictures. Android may also have ended the game meanwhile.
    seen = self.state()["frame"]
    self.shell(f"am start -n {ACTIVITY}")
    st = self.wait_for(lambda s: s.get("ready") == 1 and s.get("city") == "melbourne"
                       and (s.get("mode") == "PAUSE" and s["frame"] > seen + 30 or s.get("mode") == "TITLE"), 60, "resume Melbourne")
    self.check_health(st, "Melbourne resumed")
    print(f"[ok] Melbourne resumed: mode={st['mode']} frame {seen} -> {st['frame']}")
    if st["mode"] == "PAUSE":
      self.keep_log("Melbourne, first start")
      self.shell(f"am force-stop {PKG}")
      time.sleep(0.6)
      self.shell(f"am start -n {ACTIVITY}")
      st = self.wait_for(lambda s: s.get("ready") == 1 and s.get("mode") == "TITLE" and s.get("city") == "melbourne", 60, "Melbourne title reload")
      self.check_health(st, "Melbourne reload")
    (nx, ny), _ = self.wait_spot("FLY TO NEW YORK")
    self.keep_log("Melbourne, last start")
    self.tap_norm(nx, ny)
    st = self.wait_for(lambda s: s.get("ready") == 1 and s.get("mode") == "TITLE" and s.get("city") == "newyork", 90, "return to New York")
    self.check_health(st, "return to NY")
    print("[ok] flew back to New York cleanly")

    # 9. Check logs for fatal errors or GL/shader issues
    self.check_logs()

  @staticmethod
  def clear_results():
    """What an earlier run left must not look like the result of this one."""
    for old in [*SHOT_DIR.glob("0[1-9]_*.png"), SHOT_DIR / "app_stderr.log", SHOT_DIR / "logcat_filtered.log", SHOT_DIR / "logcat_failed.log"]:
      old.unlink(missing_ok=True)

  def keep_evidence(self):
    """After a failure: save what the device still has, and never hide the failure itself."""
    if not self.serial or not self.launched:
      return
    for save in (lambda: (SHOT_DIR / "logcat_failed.log").write_bytes(self.adb("logcat", "-d", check=False, timeout=20).stdout),
                 lambda: self.keep_log("the start that failed")):
      try:
        SHOT_DIR.mkdir(parents=True, exist_ok=True)
        save()
      except (TestFailure, OSError) as e:
        print(f"[logs] {e}")
    print(f"[logs] what there is to see is in {SHOT_DIR}")

  def check_logs(self):
    logcat = self.adb("logcat", "-d", "-v", "brief", check=False).stdout.decode("utf-8", errors="replace")
    relevant = [
        line for line in logcat.splitlines()
        if any(k in line for k in ("SDL", "OpenGL", "gridlock", "FATAL EXCEPTION", "SIGSEGV", "SIGABRT", "ANR in"))
    ]
    (SHOT_DIR / "logcat_filtered.log").write_text("\n".join(relevant) + "\n", encoding="utf-8")

    self.keep_log("New York, last start")
    bad = BAD_LOGCAT.search(logcat)
    if bad:
      raise TestFailure(f"found '{bad.group(0)}' in logcat; see {SHOT_DIR}")
    gl_lines = [l for l in relevant if "OpenGL" in l]
    print(f"[logs] clean (starts={len(self.logs)}, stderr={sum(len(t) for _, t in self.logs)}B, OpenGL lines={len(gl_lines)}, shots={len(self.shots)})")
    for l in gl_lines[:10]:
      print(f"  {l}")


def main():
  p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  p.add_argument("--apk", default=str(DEFAULT_APK), help="path to instrumented debug APK")
  p.add_argument("--avd", default="pixel_api35", help="AVD name to launch if no device is attached")
  p.add_argument("--gpu", default="host", help="emulator GPU mode (host, angle_indirect, swiftshader_indirect)")
  p.add_argument("--serial", default=None, help="adb serial of the device to use; it must be attached already")
  p.add_argument("--wipe", action="store_true", help="delete the saved games on a real device without asking")
  p.add_argument("--headless", action="store_true", help="launch emulator with -no-window")
  p.add_argument("--keep-emulator", action="store_true", help="leave launched emulator running after tests")
  args = p.parse_args()

  signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))  # so that the emulator is stopped then too
  runner = AndroidRunner(args)
  try:
    runner.ensure_device()
    runner.run_tests()
    print("\nALL ANDROID GAMEPLAY TESTS PASSED")
    return 0
  except TestFailure as e:
    print(f"\nFAIL: {e}", file=sys.stderr)
    runner.keep_evidence()
    return 1
  finally:
    runner.stop_emulator()


if __name__ == "__main__":
  sys.exit(main())
