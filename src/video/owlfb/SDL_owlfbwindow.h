#include "../../SDL_internal.h"

#ifndef SDL_owlfbwindow_h_
#define SDL_owlfbwindow_h_

#include "SDL_owlfbvideo.h"

typedef struct
{
    SDL_Window *sdl_window;
} OWLFB_WindowData;

extern int OWLFB_CreateWindow(_THIS, SDL_Window *window);
extern void OWLFB_DestroyWindow(_THIS, SDL_Window *window);

#endif /* SDL_owlfbwindow_h_ */
