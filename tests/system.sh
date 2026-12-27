# For the other scripts here: how to build on this computer. Sets libs (after the source file), exe, py and most (how many runs at a time).
case $(uname) in
  MINGW* | MSYS*)  # Git Bash on Windows; SDL3 names the unpacked SDL3-devel-...-VC.zip
    root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
    # The version that tools/install-windows-deps.ps1 installs goes first, whatever else lies there.
    for d in "$root"/build/sdl3/SDL3-3.4.22/ "$root"/build/sdl3/SDL3-*/; do [ -d "$d" ] || continue; SDL3=${SDL3:-$d}; done
    [ -f "$SDL3/include/SDL3/SDL.h" ] || { echo "no SDL 3 in build/sdl3: see CONTRIBUTING.md" >&2; exit 2; }
    sdl=$(cygpath -m "$SDL3")
    libs=(-DGRIDLOCK_SDL "-I$sdl/include" "-L$sdl/lib/x64")
    export PATH=$PATH:$(cygpath -u "$sdl")/lib/x64  # SDL3.dll
    PATH=$PATH:$(cygpath -u "$(clang++ -print-resource-dir)")/lib/windows  # what the sanitizers need
    exe=.exe py=python most=${MOST:-$((($(nproc) + 1) / 2))} windows=1
    export PYTHONUTF8=1
    ;;
  Linux)  # needs libegl-dev and libopengl-dev; without a graphics chip the processor draws, and that takes long
    libs=(-lEGL -lOpenGL -pthread)
    exe='' py=python3 most=${MOST:-$(nproc)} windows=0
    export LP_NUM_THREADS=${LP_NUM_THREADS:-1}  # threads that draw, for each scene
    ;;
  *)
    libs=(-framework Cocoa -framework OpenGL -framework CoreText -framework CoreGraphics -framework AudioToolbox)
    exe='' py=python3 most=${MOST:-1000} windows=0
    ;;
esac
[ "$most" -ge 1 ] 2>/dev/null || { echo "MOST has to be a number from 1" >&2; exit 2; }
