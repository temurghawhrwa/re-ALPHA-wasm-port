/*
 * Network driver for the Emscripten build. Replaces net_wins.c.
 *
 * Browsers have no raw UDP sockets, so LAN/Internet play is disabled. Single
 * player and the local loopback driver (net_loop.c) work without this. A
 * WebSocket-to-UDP bridge would be implemented here later.
 */
#include <stdio.h>
#include "quakedef.h"
#include "net.h"
#include "winsock.h"

char my_tcpip_address[64] = "browser";
char my_ipx_address[64] = "";

int WINS_Init(void) { return -1; }
int WINS_Shutdown(void) { return 0; }
void WINS_Listen(qboolean state) { (void)state; }
SOCKET WINS_OpenSocket(u_short port) { (void)port; return INVALID_SOCKET; }
int WINS_CloseSocket(int socket) { (void)socket; return 0; }
int WINS_Connect(void) { return -1; }
int WINS_CheckNewConnections(void) { return -1; }
int WINS_Read(int socket, void *buf, int len, struct sockaddr_in *addr)
{
	(void)socket; (void)buf; (void)len; (void)addr;
	return -1;
}
int WINS_MakeSocketBroadcastCapable(int socket) { (void)socket; return -1; }
int WINS_Broadcast(int socket, void *buf, int len) { (void)socket; (void)buf; (void)len; return -1; }
int WINS_Write(int socket, void *buf, int len, struct sockaddr_in *addr)
{
	(void)socket; (void)buf; (void)len; (void)addr;
	return -1;
}
char *WINS_AddrToString(struct sockaddr_in *addr) { (void)addr; return "browser"; }
int WINS_StringToAddr(char *string, struct sockaddr_in *addr) { (void)string; (void)addr; return -1; }
int WINS_GetSocketAddr(int socket, struct sockaddr_in *addr) { (void)socket; (void)addr; return -1; }
int WINS_GetNameFromAddr(struct sockaddr_in *addr, char *name) { (void)addr; (void)name; return -1; }
int WINS_GetAddrFromName(char *name, struct sockaddr_in *addr) { (void)name; (void)addr; return -1; }
int WINS_AddrCompare(struct sockaddr_in *a, struct sockaddr_in *b) { (void)a; (void)b; return 1; }
int WINS_GetSocketPort(struct sockaddr_in *addr) { (void)addr; return 0; }
int WINS_SetSocketPort(struct sockaddr_in *addr, u_short port) { (void)addr; (void)port; return 0; }
