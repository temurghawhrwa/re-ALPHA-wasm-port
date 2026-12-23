/* BSD-socket shim for the Winsock names used by net_datagram.c. */
#ifndef WASM_COMPAT_WINSOCK_H
#define WASM_COMPAT_WINSOCK_H
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>

typedef int SOCKET;
typedef unsigned long u_long;
typedef unsigned short u_short;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR   (-1)
#define FAR
#define closesocket(s) close(s)
#define ioctlsocket(s, cmd, argp) ioctl((s), (cmd), (argp))
#define WSAGetLastError() (errno)
#define WSAEWOULDBLOCK EWOULDBLOCK
#define WSAECONNRESET  ECONNRESET

#endif
