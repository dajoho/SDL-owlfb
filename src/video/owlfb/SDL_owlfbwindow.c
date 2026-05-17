#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_OWLFB

#include "../SDL_sysvideo.h"

#include "SDL_owlfbwindow.h"

int OWLFB_CreateWindow(_THIS, SDL_Window *window)
{
    OWLFB_WindowData *driverdata = (OWLFB_WindowData *)SDL_calloc(1, sizeof(*driverdata));
    if (!driverdata) {
        return SDL_OutOfMemory();
    }

    driverdata->sdl_window = window;
    window->driverdata = driverdata;

    if (SDL_WINDOWPOS_ISUNDEFINED(window->x)) {
        window->x = 0;
    }
    if (SDL_WINDOWPOS_ISUNDEFINED(window->y)) {
        window->y = 0;
    }

    return 0;
}

void OWLFB_DestroyWindow(_THIS, SDL_Window *window)
{
    if (window->driverdata) {
        SDL_free(window->driverdata);
        window->driverdata = NULL;
    }
}

#endif /* SDL_VIDEO_DRIVER_OWLFB */
