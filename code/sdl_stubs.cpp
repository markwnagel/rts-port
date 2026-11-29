/*
 * sdl_stubs.cpp - stand-ins for the subsystems left out of SDL2 builds:
 * DDE (talking to Westwood Chat), TCP/IP and IPX network play, and modem
 * play. Each reports "not available" or does nothing.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include "function.h"
#include "ccdde.h"
#include "tcpip.h"
#include "ipx95.h"
#include <wincomm.h>
#include <modemreg.h>

/* Globals the left-out files defined. */
bool WindowsNT = false;						// ipx95.cpp
int  ShowCommand = SW_SHOW;					// internet.cpp
bool SpawnedFromWChat = false;
bool GameStatisticsPacketSent = false;
bool ConnectionLost = false;
bool RA95AlreadyRunning = false;			// ccdde.cpp
WinModemClass *SerialPort = NULL;			// no serial ports
DDEServerClass DDEServer;
TcpipManagerClass Winsock;

/* DDE (Westwood Chat). */
DDEServerClass::DDEServerClass(void) {}
DDEServerClass::~DDEServerClass(void) {}
char *DDEServerClass::Get_MPlayer_Game_Info(void) { return NULL; }
void DDEServerClass::Delete_MPlayer_Game_Info(void) {}
void DDEServerClass::Enable(void) {}
void DDEServerClass::Disable(void) {}
int  DDEServerClass::Time_Since_Heartbeat(void) { return 0; }
BOOL Send_Data_To_DDE_Server(char *, int, int) { return FALSE; }
bool Spawn_WChat(bool) { return false; }
void Check_From_WChat(char *) {}

/* TCP/IP. */
TcpipManagerClass::TcpipManagerClass(void) {}
TcpipManagerClass::~TcpipManagerClass(void) {}
void TcpipManagerClass::Message_Handler(HWND, UINT, UINT, LONG) {}
int  TcpipManagerClass::Read(void *, int) { return 0; }
void TcpipManagerClass::Write(void *, int) {}
void TcpipManagerClass::Close(void) {}

/* IPX: no IPX here, so the game offers no network play. */
bool Load_IPX_Dll(void) { return false; }
void Unload_IPX_Dll(void) {}
int IPX_Open_Socket(unsigned short) { return -1; }
int IPX_Close_Socket(unsigned short) { return -1; }
int IPX_Get_Connection_Number(void) { return 0; }
int IPX_Get_Local_Target(unsigned char *, unsigned char *, unsigned short, unsigned char *) { return -1; }
/* The IPX DLL's entry points (function pointers in ipx95.h), never loaded. */
static BOOL __stdcall No_Initialise(void) { return FALSE; }
static BOOL __stdcall No_Get_Buffer(unsigned char *) { return FALSE; }
static void __stdcall No_Shut_Down(void) {}
static int  __stdcall No_Send(unsigned char *, unsigned char *, int, unsigned char *, unsigned char *) { return 0; }
static int  __stdcall No_Broadcast(unsigned char *, int) { return 0; }
static BOOL __stdcall No_Listen(void) { return FALSE; }
static int  __stdcall No_Open(int) { return -1; }
static void __stdcall No_Close(int) {}
static int  __stdcall No_Connection(void) { return 0; }
static int  __stdcall No_Target(unsigned char *, unsigned char *, unsigned short, unsigned char *) { return -1; }
IPXInitialiseType             IPX_Initialise = No_Initialise;
IPXGetOutstandingBuffer95Type IPX_Get_Outstanding_Buffer95 = No_Get_Buffer;
IPXShutDown95Type             IPX_Shut_Down95 = No_Shut_Down;
IPXSendPacket95Type           IPX_Send_Packet95 = No_Send;
IPXBroadcastPacket95Type      IPX_Broadcast_Packet95 = No_Broadcast;
IPXStartListening95Type       IPX_Start_Listening95 = No_Listen;
IPXOpenSocket95Type           IPX_Open_Socket95 = No_Open;
IPXCloseSocket95Type          IPX_Close_Socket95 = No_Close;
IPXGetConnectionNumber95Type  IPX_Get_Connection_Number95 = No_Connection;
IPXGetLocalTarget95           IPX_Get_Local_Target95 = No_Target;

/* Serial ports and modems: none. */
WinModemClass::WinModemClass(void) {}
WinModemClass::~WinModemClass(void) {}
HANDLE WinModemClass::Serial_Port_Open(char *, int, int, int, int, int) { return INVALID_HANDLE_VALUE; }
void WinModemClass::Serial_Port_Close(void) {}
int  WinModemClass::Read_From_Serial_Port(unsigned char *, int) { return 0; }
void WinModemClass::Write_To_Serial_Port(unsigned char *, int) {}
void WinModemClass::Wait_For_Serial_Write(void) {}
void WinModemClass::Set_Modem_Dial_Type(WinCommDialMethodType) {}
unsigned WinModemClass::Get_Modem_Status(void) { return 0; }
void WinModemClass::Set_Serial_DTR(BOOL) {}
int  WinModemClass::Get_Modem_Result(int, char *, int) { return 0; }
void WinModemClass::Dial_Modem(char *) {}
int  WinModemClass::Send_Command_To_Modem(char *, char, char *, int, int, int) { return 0; }
void WinModemClass::Set_Echo_Function(void (*)(char)) {}
void WinModemClass::Set_Abort_Function(int (*)(void)) {}
HANDLE WinModemClass::Get_Port_Handle(void) { return INVALID_HANDLE_VALUE; }
BOOL WinModemClass::Read_Serial_Chars(void) { return FALSE; }
ModemRegistryEntryClass::ModemRegistryEntryClass(int) {}
ModemRegistryEntryClass::~ModemRegistryEntryClass(void) {}
