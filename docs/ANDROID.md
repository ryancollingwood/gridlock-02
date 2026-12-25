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
| Controls | Stick and buttons on the glass, made from the same keys as a keyboard; gamepads too | The rules see only keys, so replays, tests and the network do not change |

## Stages

1. **Base.** Merge the Windows port, and run the tests on a Mac.
2. **OpenGL ES.** Shader header, texture formats, and a way round what ES lacks: depth clamp, clip distance, `glMultiDrawArrays`, the GPU's clock.
3. **Lettering.** `platform/lettering_plain.inc` offers the fifty functions of Core Graphics and Core Text that the game uses. It can be built on a Mac with `-DGRIDLOCK_PLAIN_TYPE`, where the result can be compared with the original.
4. **Android project.** `android/`, a script that fetches SDL, saves in the app's own folder, pausing, and changing cities.
5. **Controls and HUD.** Touch in `23a_touch.inc`, the layout for fingers in `20_hud.inc` (`ink.glass`), gamepad in `platform/sdl.inc`.
6. **Weight.** Half-size sign pages and shadow maps, a lower resolution, and the light version of the renderer to begin with.
7. **Proof.** Build the APK, play it in the emulator, run every test on the Mac again.

**Done when** the APK starts in the emulator, both cities can be played with touch, a game is saved and found again, and the Mac tests give the same results as before.

## Where it stands (25 December 2026)

All seven stages are done, tried in the Android 15 emulator on an M1 Max with its GPU:

- New York and Melbourne start and can be played with touch: walking, skateboard, car, map, replay, menus.
- Progress is found again after the app was ended by force, and flying from one city to the other and back works.
- 60 pictures a second at 1280 × 576. That says nothing about a phone: the emulator uses the computer's GPU.
- On the Mac, world and sound are exactly as before. Pictures differ by as little as two runs of the old version do.

Not tried yet:

- **A real phone or tablet**: speed, heat, memory, and whether the buttons are where thumbs want them. A phone without `GL_EXT_disjoint_timer_query` cannot say how busy its GPU is; there `Renderer::guess` lowers the resolution by looking at the time between pictures.
- **A gamepad.** The table of its buttons is in `src/platform/sdl.inc`.
- BMX, motorcycle, swimming, weapons and pinching the map with fingers. They use the same code as what was tried.
- The graphics being lost while the app is in the background: the game then starts again from its save.

Before it can be given to others it needs a key of its own to sign it with: `gradle assembleDebug` signs with the one for testing.
