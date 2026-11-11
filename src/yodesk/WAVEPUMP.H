// Origin: none (shared declarations)
#ifndef WAVEPUMP_H
#define WAVEPUMP_H

#include <windows.h>
#include "WAVMIX.H"
#include "GAMESIZE.H"

namespace oda::yoda
{
extern BOOL g_bWavePumpShutdown;
extern HANDLE g_hWavePumpEvent;
extern LPMIXWAVE LoadedWaves[WAVE_SLOT_COUNT];
UINT __cdecl WavePumpThread(LPVOID);

} // namespace oda::yoda
#endif
