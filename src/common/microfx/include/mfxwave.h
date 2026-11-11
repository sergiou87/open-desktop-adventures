#pragma once
#include <windows.h>

typedef LPVOID LPMIXWAVE;

#pragma pack(push, 1)
typedef struct MIXPLAYPARAMS {
    WORD wSize;
    HANDLE hMixSession;
    int iChannel;
    LPMIXWAVE lpMixWave;
    HWND hWndNotify;
    DWORD dwFlags;
    WORD wLoops;
} MIXPLAYPARAMS;
#pragma pack(pop)
typedef MIXPLAYPARAMS *LPMIXPLAYPARAMS;

#define WMIX_QUEUEWAVE 0
#define WMIX_CLEARQUEUE 1
#define WMIX_USELRUCHANNEL 2
#define WMIX_HIPRIORITY 4
#define WMIX_WAIT 8
#define WMIX_FILE 1
#define WMIX_OPENSINGLE 0
#define WMIX_OPENALL 1
#define WMIX_OPENCOUNT 2
#define WMIX_ALL 1
#define WMIX_NOREMIX 2

#ifdef __cplusplus
extern "C" {
#endif
HANDLE WINAPI WaveMixInit(void);
UINT WINAPI WaveMixActivate(HANDLE session, BOOL active);
LPMIXWAVE WINAPI WaveMixOpenWave(HANDLE session, LPCSTR filename, HINSTANCE instance, DWORD flags);
UINT WINAPI WaveMixOpenChannel(HANDLE session, int channel, DWORD flags);
UINT WINAPI WaveMixPlay(LPMIXPLAYPARAMS parameters);
UINT WINAPI WaveMixFlushChannel(HANDLE session, int channel, DWORD flags);
UINT WINAPI WaveMixCloseChannel(HANDLE session, int channel, DWORD flags);
UINT WINAPI WaveMixFreeWave(HANDLE session, LPMIXWAVE wave);
UINT WINAPI WaveMixCloseSession(HANDLE session);
void WINAPI WaveMixPump(void);
#ifdef __cplusplus
}
#endif
