/*
 * unknwn.h - IUnknown for the emulated COM interfaces (PORT_SDL2 builds).
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#ifndef PORT_WIN32EMU_UNKNWN_H
#define PORT_WIN32EMU_UNKNWN_H
#include <windows.h>

#ifdef __cplusplus
inline bool operator==(const GUID &a, const GUID &b) { return memcmp(&a, &b, sizeof(GUID)) == 0; }
inline bool operator!=(const GUID &a, const GUID &b) { return !(a == b); }
#define REFIID_ARG(x) (x)

struct IUnknown {
	virtual HRESULT QueryInterface(const IID &iid, void **object) = 0;
	virtual ULONG AddRef(void) = 0;
	virtual ULONG Release(void) = 0;
	virtual ~IUnknown() {}
};
typedef IUnknown *LPUNKNOWN;
extern const IID IID_IUnknown;
#endif

#endif
