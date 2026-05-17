#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_OWLFB

#include <errno.h>
#include <sys/ioctl.h>

#include "../SDL_pixels_c.h"
#include "../SDL_sysvideo.h"

#include "SDL_owlfbframebuffer_c.h"
#include "SDL_owlfbvideo.h"

#define OWLFB_SURFACE "_SDL_OWLFB_Surface"

static int OWLFB_WaitVSync(SDL_OWLFB_VideoData *data)
{
#ifdef FBIO_WAITFORVSYNC
    int arg = 0;

    if (!data->use_vsync) {
        return 0;
    }

    if (ioctl(data->fb_fd, FBIO_WAITFORVSYNC, &arg) == 0) {
        return 0;
    }
#endif
    return -1;
}

static SDL_Surface *OWLFB_GetSurface(SDL_Window *window)
{
    return (SDL_Surface *)SDL_GetWindowData(window, OWLFB_SURFACE);
}

int SDL_OWLFB_CreateWindowFramebuffer(_THIS, SDL_Window *window, Uint32 *format, void **pixels, int *pitch)
{
    SDL_OWLFB_VideoData *data = (SDL_OWLFB_VideoData *)_this->driverdata;
    SDL_Surface *surface;
    int w, h;

    SDL_OWLFB_DestroyWindowFramebuffer(_this, window);

    SDL_GetWindowSizeInPixels(window, &w, &h);
    surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 0, data->pixel_format);
    if (!surface) {
        return -1;
    }

    SDL_SetWindowData(window, OWLFB_SURFACE, surface);
    *format = data->pixel_format;
    *pixels = surface->pixels;
    *pitch = surface->pitch;
    return 0;
}

int SDL_OWLFB_UpdateWindowFramebuffer(_THIS, SDL_Window *window, const SDL_Rect *rects, int numrects)
{
    SDL_OWLFB_VideoData *data = (SDL_OWLFB_VideoData *)_this->driverdata;
    SDL_Surface *surface = OWLFB_GetSurface(window);
    int row;
    int bytespp;
    Uint8 *dst_base;
    Uint8 *src_base;
    int target_page = 0;
    size_t page_bytes;
    int pan_failed = 0;

    (void)rects;
    (void)numrects;

    if (!surface) {
        return SDL_SetError("Couldn't find owlfb surface for window");
    }

    bytespp = SDL_BYTESPERPIXEL(data->pixel_format);
    page_bytes = (size_t)data->finfo.line_length * (size_t)data->vinfo.yres;
    if (data->can_pan) {
        target_page = (data->current_page + 1) % data->page_count;
    }
    dst_base = (Uint8 *)data->fb_base + (page_bytes * (size_t)target_page);
    src_base = (Uint8 *)surface->pixels;

    if (!dst_base || !src_base) {
        return SDL_SetError("owlfb framebuffer not initialized");
    }

    for (row = 0; row < surface->h && row < (int)data->vinfo.yres; ++row) {
        SDL_memcpy(dst_base + (row * data->finfo.line_length),
                   src_base + (row * surface->pitch),
                   (size_t)SDL_min(surface->w, (int)data->vinfo.xres) * (size_t)bytespp);
    }

    if (data->can_pan) {
        struct fb_var_screeninfo pan_vinfo = data->vinfo;

        (void)OWLFB_WaitVSync(data);

        pan_vinfo.xoffset = 0;
        pan_vinfo.yoffset = (Uint32)(target_page * (int)data->vinfo.yres);
        if (ioctl(data->fb_fd, FBIOPAN_DISPLAY, &pan_vinfo) == 0) {
            data->vinfo = pan_vinfo;
            data->current_page = target_page;
        } else {
            pan_failed = 1;
        }
    }

    if (!data->can_pan || pan_failed) {
        dst_base = (Uint8 *)data->fb_base;
        for (row = 0; row < surface->h && row < (int)data->vinfo.yres; ++row) {
            SDL_memcpy(dst_base + (row * data->finfo.line_length),
                       src_base + (row * surface->pitch),
                       (size_t)SDL_min(surface->w, (int)data->vinfo.xres) * (size_t)bytespp);
        }

        if (pan_failed) {
            SDL_LogWarn(SDL_LOG_CATEGORY_VIDEO,
                        "owlfb: FBIOPAN_DISPLAY failed (%s), falling back to front-buffer copy",
                        strerror(errno));
            data->can_pan = SDL_FALSE;
            data->current_page = 0;
        }
    }

    return 0;
}

void SDL_OWLFB_DestroyWindowFramebuffer(_THIS, SDL_Window *window)
{
    SDL_Surface *surface = (SDL_Surface *)SDL_SetWindowData(window, OWLFB_SURFACE, NULL);
    SDL_FreeSurface(surface);
}

#endif /* SDL_VIDEO_DRIVER_OWLFB */
