// Origin: none (SDK interface declarations)
// WaveMix interface of WAVMIX32.DLL as the game's SDK header declared it:
// byte-packed parameter blocks and WINAPI entry points with C linkage.
// Declarations follow the published API; the wording here is our own.
#ifndef WAVMIX_H
#define WAVMIX_H

#ifdef ODA_PORTABLE
#include <mfxwave.h>
#else
#ifdef __cplusplus
extern "C" {
#endif

// The DLL shares these structures with its Win16 build, so pack to bytes.
#pragma pack(1)

typedef LPVOID LPMIXWAVE;

// MIXPLAYPARAMS.dwFlags
#define WMIX_QUEUEWAVE     0x00
#define WMIX_CLEARQUEUE    0x01
#define WMIX_USELRUCHANNEL 0x02
#define WMIX_HIPRIORITY    0x04
#define WMIX_WAIT          0x08

typedef struct
{
    WORD wSize;
    HANDLE hMixSession;
    int iChannel;
    LPMIXWAVE lpMixWave;
    HWND hWndNotify;
    DWORD dwFlags;
    WORD wLoops;        // 0xFFFF repeats until the channel is flushed
}
MIXPLAYPARAMS, *PMIXPLAYPARAM, FAR *LPMIXPLAYPARAMS;

typedef struct
{
    WORD wSize;
    BYTE bVersionMajor;
    BYTE bVersionMinor;
    char szDate[12];
    DWORD dwFormats;
}
WAVEMIXINFO, *PWAVEMIXINFO, FAR *LPWAVEMIXINFO;

// MIXCONFIG.dwFlags
#define WMIX_CONFIG_CHANNELS     0x1
#define WMIX_CONFIG_SAMPLINGRATE 0x2

typedef struct
{
    WORD wSize;
    DWORD dwFlags;
    WORD wChannels;     // 1 mono, 2 stereo
    WORD wSamplingRate; // 11, 22 or 44 kHz
}
MIXCONFIG, *PMIXCONFIG, FAR *LPMIXCONFIG;

WORD WINAPI WaveMixGetInfo(LPWAVEMIXINFO lpWaveMixInfo);

// Session calls report waveOut-style MMSYSERR codes.
HANDLE WINAPI WaveMixInit(void);
HANDLE WINAPI WaveMixConfigureInit(LPMIXCONFIG lpConfig);
UINT WINAPI WaveMixActivate(HANDLE hMixSession, BOOL fActivate);

// WaveMixOpenWave sources
#define WMIX_FILE     0x0001
#define WMIX_RESOURCE 0x0002
#define WMIX_MEMORY   0x0004
LPMIXWAVE WINAPI WaveMixOpenWave(HANDLE hMixSession, LPSTR szWaveFilename,
    HINSTANCE hInst, DWORD dwFlags);

// WaveMixOpenChannel modes
#define WMIX_OPENSINGLE 0
#define WMIX_OPENALL    1
#define WMIX_OPENCOUNT  2
UINT WINAPI WaveMixOpenChannel(HANDLE hMixSession, int iChannel, DWORD dwFlags);

UINT WINAPI WaveMixPlay(LPMIXPLAYPARAMS lpMixPlayParams);

// WaveMixFlushChannel flags
#define WMIX_ALL     0x0001
#define WMIX_NOREMIX 0x0002
UINT WINAPI WaveMixFlushChannel(HANDLE hMixSession, int iChannel, DWORD dwFlags);
UINT WINAPI WaveMixCloseChannel(HANDLE hMixSession, int iChannel, DWORD dwFlags);

UINT WINAPI WaveMixFreeWave(HANDLE hMixSession, LPMIXWAVE lpMixWave);
UINT WINAPI WaveMixCloseSession(HANDLE hMixSession);
void WINAPI WaveMixPump(void);

#pragma pack()

#ifdef __cplusplus
}
#endif

#endif // ODA_PORTABLE
#endif
