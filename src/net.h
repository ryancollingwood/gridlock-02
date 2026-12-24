// ============================================================================
//  NET
//     Takes the world from the computer that runs it to those that look on, and
//     their keys back. Uses core.h and snapshot.h only: it carries things and
//     does not know what they are for. Section 22a decides what is sent.
//
//     Bytes     Writer, Reader: numbers with a fixed size and byte order. One
//               pass(io, thing) lists the fields for both directions. A Reader
//               never reads past the end, brings every number into its range
//               and turns `bad` when something cannot be true
//     Packing   pass() for everything in a Snap; slotId, a number for each thing
//     Sockets   Udp, Tcp: they never wait. Weather: loss and delay, for tests
//     Stream    Teller sends one guest what has changed and sends it again when
//               it was lost; Listener puts it in order; Hist: a thing at any
//               moment between the last few times it was heard of; Clock
//
//     Whatever arrives may be wrong or meant to harm: nothing is used as an
//     index, a length or a kind before a Reader has checked it.
// ============================================================================
#pragma once

#if defined(__APPLE__)  // what the game calls the thing it runs on
#define HERE "Mac"
#elif defined(__ANDROID__)
#define HERE "device"
#else
#define HERE "computer"
#endif
#ifndef _WIN32
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "core.h"
#include "snapshot.h"

#include "net/00_winsock.inc"  // the same functions on Windows
#include "net/01_bytes.inc"  // Writer, Reader
#include "net/02_packing.inc"  // pass(): the fields of everything in a Snap; slots
#include "net/03_sockets.inc"  // Addr, Udp, Tcp, Weather
#include "net/04_stream.inc"  // Teller, Listener, Hist, Clock
