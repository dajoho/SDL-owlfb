#include "../../SDL_internal.h"

#ifndef SDL_owlfbvideo_h_
#define SDL_owlfbvideo_h_

#include "../SDL_sysvideo.h"

#include <linux/fb.h>

typedef struct
{
    int fb_fd;
    struct fb_fix_screeninfo finfo;
    struct fb_var_screeninfo orig_vinfo;
    struct fb_var_screeninfo vinfo;
    Uint32 pixel_format;
    void *fb_base;
    size_t fb_size;
    int page_count;
    int current_page;
    SDL_bool can_pan;
    SDL_bool use_vsync;
    SDL_bool restore_vinfo;
} SDL_OWLFB_VideoData;

extern VideoBootStrap OWLFB_bootstrap;

#endif /* SDL_owlfbvideo_h_ */
