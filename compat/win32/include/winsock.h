/*
 * winsock.h - the Winsock subset this code uses (PORT_SDL2 builds). Network
 * play is not part of these builds; this keeps the code that formats packet
 * data (htons and friends) and the socket types used in declarations.
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#ifndef PORT_WIN32EMU_WINSOCK_H
#define PORT_WIN32EMU_WINSOCK_H
#include <windows.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>

typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
typedef struct in_addr IN_ADDR, *LPIN_ADDR;
typedef struct sockaddr SOCKADDR, *LPSOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN, *LPSOCKADDR_IN;
typedef struct hostent HOSTENT, *LPHOSTENT;
#define MAXGETHOSTSTRUCT 1024
#define WSADESCRIPTION_LEN 256
#define WSASYS_STATUS_LEN 128
typedef struct WSAData {
	WORD wVersion, wHighVersion;
	char szDescription[WSADESCRIPTION_LEN + 1];
	char szSystemStatus[WSASYS_STATUS_LEN + 1];
	unsigned short iMaxSockets, iMaxUdpDg;
	char *lpVendorInfo;
} WSADATA, *LPWSADATA;
static inline int WSAStartup(WORD, LPWSADATA data) { if (data) memset(data, 0, sizeof(*data)); return 10091; /* WSASYSNOTREADY */ }
static inline int WSACleanup(void) { return 0; }
static inline int WSAGetLastError(void) { return 10091; }
static inline int closesocket(SOCKET s) { return s >= 0 ? close(s) : -1; }
#endif
