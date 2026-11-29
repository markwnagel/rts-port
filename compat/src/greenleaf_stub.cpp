/*
 * greenleaf_stub.cpp - every Greenleaf serial/modem call fails.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 * The proprietary Greenleaf Communications Library is not available; the
 * Win32 build uses win32lib/wincomm for serial ports instead.
 */
#include "modem.h"
#include <stddef.h>

extern "C" {
PORT *PortOpenGreenleafFast(int, long, char, int, int) { return NULL; }
int  PortClose(PORT *) { return ASGENERALERROR; }
int  GetLineStatus(PORT *) { return 0; }
void ClearLineStatus(PORT *) {}
long SpaceUsedInRXBuffer(PORT *) { return 0; }
long SpaceUsedInTXBuffer(PORT *) { return 0; }
int  ClearError(PORT *) { return ASSUCCESS; }
int  ReadBuffer(PORT *, char *, unsigned) { return ASGENERALERROR; }
int  WriteBuffer(PORT *, char *, unsigned) { return ASGENERALERROR; }
int  SetDtr(PORT *, int) { return ASGENERALERROR; }
int  UseRtsCts(PORT *, int) { return ASGENERALERROR; }
int  GetModemStatus(PORT *) { return 0; }
int  HMInputLine(PORT *, long, char *buffer, int) { if (buffer) buffer[0] = 0; return 0; }
int  HMWaitForOK(long, char *) { return ASGENERALERROR; }
int  HMSetDialingMethod(PORT *, int) { return ASGENERALERROR; }
int  HMDial(PORT *, char *) { return ASGENERALERROR; }
int  HMAnswer(PORT *) { return ASGENERALERROR; }
int  HMSendString(PORT *, char *) { return ASGENERALERROR; }
int  HMSendStringNoWait(PORT *, char *, int) { return ASGENERALERROR; }
void HMSetUpEchoRoutine(void (*)(char)) {}
void HMSetUpAbortKey(unsigned) {}
}
