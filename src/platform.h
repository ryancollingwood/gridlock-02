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
//     Lettering, saves, sockets and random numbers still speak to the system
//     themselves: see docs/REARCHITECTURE.md.
// ============================================================================
#pragma once

#include "platform/interface.inc"  // Speaker, DeskEvent, DeskOwner, Desk
