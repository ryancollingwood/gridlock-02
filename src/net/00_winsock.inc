// ---- sockets on Windows, under the names that other systems use ----
// Windows has the same functions with other types, and reports errors in a place of its own. These take what 03_sockets.inc gives them. A socket is an int here
// too: Windows promises that only 32 bits of one matter, and INVALID_SOCKET becomes -1.
#if defined(_WIN32) && !defined(GRIDLOCK_WINSOCK)
#define GRIDLOCK_WINSOCK
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS  // getenv and fopen are fine
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <mswsock.h>
#include <errno.h>
#include <cstdint>
#include <vector>
#pragma comment(lib, "ws2_32")
#pragma comment(lib, "iphlpapi")
// Words that Windows takes for itself and the game uses as names. Include other headers of Windows before this line only.
#undef near
#undef far
#undef small
#undef NEAR
#undef FAR
#undef IN
#undef OUT
#undef TEXT

typedef intptr_t ssize_t;
struct WinsockStart {
  WinsockStart() {
    WSADATA d;
    WSAStartup(MAKEWORD(2, 2), &d);
  }
};
static WinsockStart gWinsock;

static intptr_t sockResult(int k) {  // puts the error where the callers look
  if (k == SOCKET_ERROR) {
    const int e = WSAGetLastError();
    errno = e == WSAEWOULDBLOCK ? EWOULDBLOCK : e == WSAEINTR ? EINTR : EIO;
  }
  return k;
}
static int setsockopt(int fd, int level, int what, const int *v, size_t n) { return ::setsockopt((SOCKET)fd, level, what, (const char *)v, (int)n); }
static int getsockopt(int fd, int level, int what, int *v, socklen_t *n) { return ::getsockopt((SOCKET)fd, level, what, (char *)v, n); }
static intptr_t sendto(int fd, const uint8_t *b, size_t n, int how, const sockaddr *a, size_t an) {
  return sockResult(::sendto((SOCKET)fd, (const char *)b, (int)n, how, a, (int)an));
}
static intptr_t recvfrom(int fd, uint8_t *b, size_t n, int how, sockaddr *a, socklen_t *an) {
  return sockResult(::recvfrom((SOCKET)fd, (char *)b, (int)n, how, a, an));
}
static intptr_t send(int fd, const uint8_t *b, size_t n, int how) { return sockResult(::send((SOCKET)fd, (const char *)b, (int)n, how)); }
static intptr_t recv(int fd, uint8_t *b, size_t n, int how) { return sockResult(::recv((SOCKET)fd, (char *)b, (int)n, how)); }
static int connect(int fd, const sockaddr *a, size_t n) {
  const int k = ::connect((SOCKET)fd, a, (int)n);
  if (k) errno = WSAGetLastError() == WSAEWOULDBLOCK ? EINPROGRESS : EIO;  // Windows says "would wait" while it is still ringing
  return k;
}
#endif
