/*
 * modem.h - stand-in for the proprietary Greenleaf Communications Library.
 *
 * The Win32 build talks to serial ports through win32lib/wincomm; only the
 * DOS code paths call Greenleaf. These declarations let shared code compile.
 * compat/src/greenleaf_stub.cpp makes every call fail (ASGENERALERROR).
 */
#pragma once

#define ASSUCCESS        0
#define ASBUFREMPTY     -1
#define ASUSERABORT     -2
#define ASIRQINUSE      -3
#define ASGENERALERROR  -99

#define COM1 0
#define COM2 1
#define COM3 2
#define COM4 3
#define COM5 4
#define COM6 5
#define COM7 6
#define COM8 7

/* Modem status bits (UART MSR layout), as Greenleaf defined them. */
enum { CTS_SET = 0x10, DSR_SET = 0x20, RI_SET = 0x40, CD_SET = 0x80 };

#define NOKEY 0

typedef struct PORT_STRUCT {
	int status;
	int handle;
} PORT;

#ifdef __cplusplus
extern "C" {
#endif
PORT *PortOpenGreenleafFast(int port, long baud, char parity, int wordlen, int stopbits);
int  PortClose(PORT *port);
int  GetLineStatus(PORT *port);
void ClearLineStatus(PORT *port);
long SpaceUsedInRXBuffer(PORT *port);
long SpaceUsedInTXBuffer(PORT *port);
int  ClearError(PORT *port);
int  ReadBuffer(PORT *port, char *buffer, unsigned count);
int  WriteBuffer(PORT *port, char *buffer, unsigned count);
int  SetDtr(PORT *port, int state);
int  UseRtsCts(PORT *port, int state);
int  GetModemStatus(PORT *port);
int  HMInputLine(PORT *port, long ticks, char *buffer, int size);
int  HMWaitForOK(long ticks, char *buffer);
int  HMSetDialingMethod(PORT *port, int method);
int  HMDial(PORT *port, char *string);
int  HMAnswer(PORT *port);
int  HMSendString(PORT *port, char *string);
int  HMSendStringNoWait(PORT *port, char *string, int terminator);
void HMSetUpEchoRoutine(void (*func)(char c));
void HMSetUpAbortKey(unsigned key);
#ifdef __cplusplus
}
#endif
