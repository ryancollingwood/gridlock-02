# Android

The plan for running the game on Android phones and tablets, and how far it is.

## Decisions

| Question | Choice | Why |
| --- | --- | --- |
| Base | The Windows port: files, memory, sockets and lettering are already behind `src/platform/` | Android needs the same cuts |
| Window, sound, touch, gamepad | SDL 3, built from source with the game | The SDL version exists already |
| Graphics | OpenGL ES 3.1 with float render targets | Depth textures with four samples need 3.1. The desktop code stays as it is; differences are in `platform/gl_es.inc` |
| Lettering | A small painter of our own, with stb_truetype and free fonts | Android offers C++ no lettering of its own. The same code can serve Linux |
| Processor | `arm64-v8a` | Every phone fast enough for the game |
| Oldest Android | 8.0 (API 26) | Has everything the game calls |
| Build | Gradle and CMake in `android/`; the game stays one compilation | The Mac and Windows builds do not change |
| Playing with others | Left out, in New York and in Melbourne: no entry in the menu, and the app does not ask Android for the network | Not needed, as agreed on 25 December 2026. The code is still compiled in, but without that permission Android refuses it every connection |
| Levels | Left out as well: no entry in the menu. The editor has no controls for fingers yet, and every new level begins in it | A task of its own |
| HUD | A layout of its own: larger, map at the upper left, speed in one line at the foot, lower corners for the thumbs | The one for keyboards has the map and the speedometer where the thumbs go |
| Controls | Stick and buttons on the glass, made from the same keys as a keyboard; gamepads too | The rules see only keys, so replays, tests and the network do not change. The one exception is `Input::lean`: how far the stick is pushed to the side, for steering the board finely. It is not sent to a host, who goes by the keys: a good lean of the mouse counts as one there |

## Stages

1. **Base.** Merge the Windows port, and run the tests on a Mac.
2. **OpenGL ES.** Shader header, texture formats, and a way round what ES lacks: depth clamp, clip distance, `glMultiDrawArrays`, the GPU's clock.
3. **Lettering.** `platform/lettering_plain.inc` offers the fifty functions of Core Graphics and Core Text that the game uses. It can be built on a Mac with `-DGRIDLOCK_PLAIN_TYPE`, where the result can be compared with the original.
4. **Android project.** `android/`, a script that fetches SDL, saves in the app's own folder, pausing, and changing cities.
5. **Controls and HUD.** Touch in `23b_touch.inc`, the layout for fingers in `20_hud.inc` (`ink.glass`), gamepad in `platform/sdl.inc`.
6. **Weight.** Half-size sign pages and shadow maps, a lower resolution, and the light version of the renderer to begin with.
7. **Proof.** Build the APK, play it in the emulator, run every test on the Mac again.

**Done when** the APK starts in the emulator, both cities can be played with touch, a game is saved and found again, and the Mac tests give the same results as before.

## The stick, the menus and the map

- **The stick stays where it is.** A finger that lands on it, or up to 0.7 of its radius beside the ring, steers at once, by its distance from the middle, and may then go as far as it likes. Everywhere else a finger looks around.
- **The controls can be moved:** OPTIONS, *Touch controls* (`Front::MOVE`; there on Android, and elsewhere when fingers are in use). The stick is in the same place for every way of getting about; the buttons under the right thumb have a place for each: on foot, skateboard, BMX, motorcycle, car, swimming. RESET puts back the stick and the buttons of the way that is shown. The small buttons at the top, the map and the weapon badge stay. The distances from the usual places are in `touch.txt` in the folder with the saved games, one file for all cities (`Touch::keep`, `load`), written whenever a finger lets go. A place outside the picture is moved inside it, so the file also suits another screen.
- **On the board** the stick steers by degrees: gently near the middle, as much as a key at the ring. With a mouse, moving it sideways does the same (`Game::MouseSteer`); it goes back to the middle by itself, *Mouse speed* applies, and A and D go first.
- **At the wheel and on a motorcycle** the stick forwards is gas and backwards the brake, then reverse. The buttons GAS and BRAKE do the same, and win when the stick says the opposite.
- **The menus** are one and a half times as large as they were, on every system. *Menu size* in OPTIONS makes them from 10% to 300% of that (`Front::size`, saved as `menu_size`, for each city by itself). What does not fit is rolled with a finger, the wheel or the keys, and the list of controls has three, two or one columns. Below 60% and above 200% there is a button NORMAL SIZE that is always equally large.
- **The entries on the left** can be pressed from every page. When a page no longer fits beside them, on a phone above about 140%, it takes their place, and *Back* leads to them. The entry under the mouse is highlighted, also while a page is open. On the title the name of the game stands at the upper right, so that all entries fit at the normal size; where there is no room beside them it stands above, smaller.
- **The map** zooms in until 300 feet fill the width. Its legend and texts follow the menu size as far as there is room. CLEAR PIN takes the pin away, on a keyboard X.
- The HUD and the buttons on the glass do not follow the menu size.

## Automated testing

`tests/android.py` drives the Android build over `adb` using an opt-in hook (`src/24_test_hook.inc`), enabled only when built with `gradle assembleDebug -PtestHook=1` (`-DGRIDLOCK_TEST_HOOK`). It writes state telemetry to `files/test_state.txt` and reads multi-touch commands from `files/test_cmd.txt`, routing them through `Window::event()` without bypassing touch controls or game rules and without adding Android network permissions. Normal builds leave the hook compiled out. See [CONTRIBUTING.md](../CONTRIBUTING.md#testing-on-android) for commands.

## Where it stands (26 December 2026)

All seven stages are done, and `merge/android-and-level-editor` builds cleanly, also from an empty build folder, and passes `tests/android.py` in the headless Android 15 (`arm64-v8a`) emulator on an M1 Max (`-gpu host -feature GuestAngle` for OpenGL ES 3.1 via MoltenVK):

- New York and Melbourne start and pass automated touch gameplay checks: title/menus (`MULTIPLAYER` and `LEVELS` hidden), walking/jumping/punching/camera drag, skateboarding and a multi-touch kickflip, walking to and stealing a car, driving with horn and braking, two-finger map pinch zoom, VHS replay, and flying between cities and back.
- Coming back from the background shows new pictures again, not only the old state.
- Background saves persist across force-stop (`save.txt`, `melbourne.txt`, `city.txt`) and `CONTINUE` appears on relaunch.
- About 60 pictures a second at 1280 × 576 (scaled onto 2400 × 1080), with zero OpenGL errors, zero `Game::sane` rescues, and an empty `files/log.txt` after each of the five starts. That says nothing about a phone: the emulator uses the computer's GPU.
- The uninstrumented debug APK builds cleanly and launches to the title screen without errors.
- On the Mac, `tests/compare.sh` reports the compiled programs are identical with the opt-in hook compiled out.

Not tried yet:

- **More of a real phone, and a tablet**: f3a5e52 and 2d26dd5 ran on a Pixel 8 Pro, but nobody has written down speed, heat and memory there. Whoever wants the buttons elsewhere can now move them. A phone without `GL_EXT_disjoint_timer_query` cannot say how busy its GPU is; there `Renderer::guess` lowers the resolution by looking at the time between pictures.
- **A gamepad.** The table of its buttons is in `src/platform/sdl.inc`.
- BMX, motorcycle, swimming and weapons. They use the same code as what was tried.
- The graphics being lost while the app is in the background: the game then starts again from its save.

Before it can be given to others it needs a key of its own to sign it with: `gradle assembleDebug` signs with the one for testing.
