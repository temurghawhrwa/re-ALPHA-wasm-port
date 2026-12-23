/* IPX driver stubs (no IPX in browsers). Signatures copied from net_datagram.c. */
#include "quakedef.h"
#include "net.h"

int WIPX_Init(void) { return -1; }
void WIPX_Shutdown(void) {  }
void WIPX_Listen(qboolean state) { (void)state;  }
int WIPX_OpenSocket(int port) { (void)port; return -1; }
int WIPX_Connect(void) { return -1; }
void WIPX_CloseSocket(int socket) { (void)socket;  }
int WIPX_CheckNewConnections(void) { return -1; }
int WIPX_Read(int socket, void *buf, int len, struct sockaddr *addr) { (void)socket; (void)buf; (void)len; (void)addr; return -1; }
int WIPX_Write(int socket, void *buf, int len, struct sockaddr *addr) { (void)socket; (void)buf; (void)len; (void)addr; return -1; }
int WIPX_Broadcast(int socket, void *buf, int len) { (void)socket; (void)buf; (void)len; return -1; }
char * WIPX_AddrToString(struct sockaddr *addr) { (void)addr; return NULL; }
int WIPX_GetSocketAddr(int socket, struct sockaddr *addr) { (void)socket; (void)addr; return -1; }
int WIPX_GetNameFromAddr(struct sockaddr *addr, char *name) { (void)addr; (void)name; return -1; }
int WIPX_GetAddrFromName(char *name, struct sockaddr *addr) { (void)name; (void)addr; return -1; }
int WIPX_AddrCompare(struct sockaddr *addr1, struct sockaddr *addr2) { (void)addr1; (void)addr2; return -1; }
int WIPX_GetSocketPort(struct sockaddr *addr) { (void)addr; return -1; }
int WIPX_SetSocketPort(struct sockaddr *addr, int port) { (void)addr; (void)port; return -1; }
