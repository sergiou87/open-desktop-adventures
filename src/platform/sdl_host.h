#pragma once

#ifndef __PSP__
#define SDL_MAIN_HANDLED
#endif
#if ODA_SDL_VERSION == 2
#include <SDL.h>
#else
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#endif

namespace oda::sdl
{
inline bool initialize_video()
{
#if ODA_SDL_VERSION == 2
    return SDL_Init(SDL_INIT_VIDEO) == 0;
#else
    return SDL_Init(SDL_INIT_VIDEO);
#endif
}

inline bool show_message_box(const SDL_MessageBoxData *data, int *choice)
{
#if ODA_SDL_VERSION == 2
    return SDL_ShowMessageBox(data, choice) == 0;
#else
    return SDL_ShowMessageBox(data, choice);
#endif
}

inline int run_app(int argc, char **argv, int (*main_function)(int, char **))
{
#if ODA_SDL_VERSION == 2
#ifndef __PSP__
    SDL_SetMainReady();
#endif
    return main_function(argc, argv);
#else
    return SDL_RunApp(argc, argv, main_function, nullptr);
#endif
}
} // namespace oda::sdl
