// ============================================================================
//  PLATFORM
//     What the game asks of the operating system: sound output, a window with
//     OpenGL in it, keys and mouse, and starting itself again. This file says
//     what is offered and names no system. How it is done is in one of
//
//     platform/mac.inc      Cocoa and Core Audio; the usual choice
//     platform/sdl.inc      SDL 3, with -DGRIDLOCK_SDL
//     platform/restart.inc  starting the program again; for both
//
//     gridlock.cpp adds system.inc (files, chance, memory), and on Windows
//     gl_windows.inc (OpenGL) and lettering_windows.inc (signs and words).
//     Sockets are in net/. On a Mac lettering speaks to the system itself: see
//     docs/REARCHITECTURE.md.
// ============================================================================
#pragma once

#include "platform/interface.inc"  // Speaker, DeskEvent, DeskOwner, Desk
