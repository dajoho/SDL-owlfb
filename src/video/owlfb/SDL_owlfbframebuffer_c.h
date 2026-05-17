#include "../../SDL_internal.h"

#ifndef SDL_owlfbframebuffer_c_h_
#define SDL_owlfbframebuffer_c_h_

#include "../SDL_sysvideo.h"

extern int SDL_OWLFB_CreateWindowFramebuffer(_THIS, SDL_Window *window, Uint32 *format, void **pixels, int *pitch);
extern int SDL_OWLFB_UpdateWindowFramebuffer(_THIS, SDL_Window *window, const SDL_Rect *rects, int numrects);
extern void SDL_OWLFB_DestroyWindowFramebuffer(_THIS, SDL_Window *window);

#endif /* SDL_owlfbframebuffer_c_h_ */
