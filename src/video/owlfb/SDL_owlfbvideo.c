#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_OWLFB

#include <fcntl.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "SDL_hints.h"
#include "SDL_pixels.h"
#include "SDL_video.h"

#include "SDL_owlfbframebuffer_c.h"
#include "SDL_owlfbvideo.h"
#include "SDL_owlfbwindow.h"

#define OWLFBVID_DRIVER_NAME "owlfb"

static int OWLFB_ParseEnvInt(const char *name, int default_value, int min_value, int max_value)
{
    const char *value = SDL_getenv(name);
    long parsed;
    char *endptr = NULL;

    if (!value || !*value) {
        return default_value;
    }

    parsed = strtol(value, &endptr, 10);
    if (!endptr || *endptr != '\0') {
        return default_value;
    }
    if (parsed < min_value) {
        return min_value;
    }
    if (parsed > max_value) {
        return max_value;
    }
    return (int)parsed;
}

static int OWLFB_Available(void)
{
    const char *driver = SDL_GetHint(SDL_HINT_VIDEODRIVER);
    const char *fbdev = SDL_getenv("SDL_OWLFB_DEVICE");

    if (driver && SDL_strcmp(driver, OWLFBVID_DRIVER_NAME) != 0) {
        return 0;
    }

    if (!fbdev || !*fbdev) {
        fbdev = "/dev/fb0";
    }

    return access(fbdev, R_OK | W_OK) == 0;
}

static Uint32 OWLFB_PixelFormatFromVar(const struct fb_var_screeninfo *vinfo)
{
    Uint32 rmask = 0, gmask = 0, bmask = 0, amask = 0;

    if (vinfo->red.length) {
        rmask = ((1u << vinfo->red.length) - 1u) << vinfo->red.offset;
    }
    if (vinfo->green.length) {
        gmask = ((1u << vinfo->green.length) - 1u) << vinfo->green.offset;
    }
    if (vinfo->blue.length) {
        bmask = ((1u << vinfo->blue.length) - 1u) << vinfo->blue.offset;
    }
    if (vinfo->transp.length) {
        amask = ((1u << vinfo->transp.length) - 1u) << vinfo->transp.offset;
    }

    return SDL_MasksToPixelFormatEnum(vinfo->bits_per_pixel, rmask, gmask, bmask, amask);
}

static int OWLFB_RemapFramebuffer(SDL_OWLFB_VideoData *data)
{
    if (ioctl(data->fb_fd, FBIOGET_FSCREENINFO, &data->finfo) < 0) {
        return -1;
    }

    if (ioctl(data->fb_fd, FBIOGET_VSCREENINFO, &data->vinfo) < 0) {
        return -1;
    }

    if (data->fb_base) {
        munmap(data->fb_base, data->fb_size);
        data->fb_base = NULL;
        data->fb_size = 0;
    }

    data->fb_size = (size_t)data->finfo.smem_len;
    data->fb_base = mmap(NULL, data->fb_size, PROT_READ | PROT_WRITE, MAP_SHARED, data->fb_fd, 0);
    if (data->fb_base == MAP_FAILED) {
        data->fb_base = NULL;
        data->fb_size = 0;
        return -1;
    }

    return 0;
}

static void OWLFB_ConfigurePaging(SDL_OWLFB_VideoData *data)
{
    int requested_pages;

    data->page_count = 1;
    data->current_page = 0;
    data->can_pan = SDL_FALSE;
    data->use_vsync = OWLFB_ParseEnvInt("SDL_OWLFB_VSYNC", 1, 0, 1) ? SDL_TRUE : SDL_FALSE;

    requested_pages = OWLFB_ParseEnvInt("SDL_OWLFB_PAGES", 3, 1, 8);
    if (requested_pages > 1) {
        struct fb_var_screeninfo want = data->vinfo;

        want.activate = FB_ACTIVATE_NOW;
        want.xoffset = 0;
        want.yoffset = 0;
        want.yres_virtual = want.yres * requested_pages;

        if (ioctl(data->fb_fd, FBIOPUT_VSCREENINFO, &want) == 0) {
            data->restore_vinfo = SDL_TRUE;
            if (OWLFB_RemapFramebuffer(data) < 0) {
                SDL_Log("owlfb: remap after FBIOPUT_VSCREENINFO failed, keeping old mapping");
            }
        }
    }

    if (data->vinfo.yres > 0) {
        data->page_count = (int)(data->vinfo.yres_virtual / data->vinfo.yres);
    }
    if (data->page_count < 1) {
        data->page_count = 1;
    }

    if (data->page_count > 1 && data->finfo.ypanstep > 0) {
        data->can_pan = SDL_TRUE;
    }
}

#ifdef SDL_INPUT_LINUXEV
void SDL_EVDEV_Init(void);
void SDL_EVDEV_Poll(void);
void SDL_EVDEV_Quit(void);
static void OWLFB_PumpEvents(_THIS)
{
    (void)_this;
    SDL_EVDEV_Poll();
}
#else
static void OWLFB_PumpEvents(_THIS)
{
    (void)_this;
}
#endif

static int OWLFB_VideoInit(_THIS)
{
    const char *fbdev = SDL_getenv("SDL_OWLFB_DEVICE");
    SDL_DisplayMode mode;
    SDL_OWLFB_VideoData *data = (SDL_OWLFB_VideoData *)_this->driverdata;

    if (!fbdev || !*fbdev) {
        fbdev = "/dev/fb0";
    }

    data->fb_fd = open(fbdev, O_RDWR);
    if (data->fb_fd < 0) {
        return SDL_SetError("owlfb: failed to open %s", fbdev);
    }

    if (ioctl(data->fb_fd, FBIOGET_FSCREENINFO, &data->finfo) < 0) {
        close(data->fb_fd);
        data->fb_fd = -1;
        return SDL_SetError("owlfb: FBIOGET_FSCREENINFO failed");
    }

    if (ioctl(data->fb_fd, FBIOGET_VSCREENINFO, &data->vinfo) < 0) {
        close(data->fb_fd);
        data->fb_fd = -1;
        return SDL_SetError("owlfb: FBIOGET_VSCREENINFO failed");
    }

    data->orig_vinfo = data->vinfo;

    data->fb_size = (size_t)data->finfo.smem_len;
    data->fb_base = mmap(NULL, data->fb_size, PROT_READ | PROT_WRITE, MAP_SHARED, data->fb_fd, 0);
    if (data->fb_base == MAP_FAILED) {
        data->fb_base = NULL;
        close(data->fb_fd);
        data->fb_fd = -1;
        return SDL_SetError("owlfb: mmap failed");
    }

    OWLFB_ConfigurePaging(data);

    data->pixel_format = OWLFB_PixelFormatFromVar(&data->vinfo);
    if (data->pixel_format == SDL_PIXELFORMAT_UNKNOWN) {
        data->pixel_format = SDL_PIXELFORMAT_ARGB8888;
    }

    SDL_zero(mode);
    mode.format = data->pixel_format;
    mode.w = (int)data->vinfo.xres;
    mode.h = (int)data->vinfo.yres;
    mode.refresh_rate = 60;
    mode.driverdata = NULL;

    if (SDL_AddBasicVideoDisplay(&mode) < 0) {
        return -1;
    }

    SDL_AddDisplayMode(&_this->displays[0], &mode);

#ifdef SDL_INPUT_LINUXEV
    SDL_EVDEV_Init();
#endif

    return 0;
}

static void OWLFB_VideoQuit(_THIS)
{
    SDL_OWLFB_VideoData *data = (SDL_OWLFB_VideoData *)_this->driverdata;

#ifdef SDL_INPUT_LINUXEV
    SDL_EVDEV_Quit();
#endif

    if (data) {
        if (data->restore_vinfo) {
            ioctl(data->fb_fd, FBIOPAN_DISPLAY, &data->orig_vinfo);
            ioctl(data->fb_fd, FBIOPUT_VSCREENINFO, &data->orig_vinfo);
        }
        if (data->fb_base) {
            munmap(data->fb_base, data->fb_size);
            data->fb_base = NULL;
        }
        if (data->fb_fd >= 0) {
            close(data->fb_fd);
            data->fb_fd = -1;
        }
    }
}

static void OWLFB_DeleteDevice(SDL_VideoDevice *device)
{
    if (device->driverdata) {
        SDL_free(device->driverdata);
    }
    SDL_free(device);
}

static SDL_VideoDevice *OWLFB_CreateDevice(void)
{
    SDL_VideoDevice *device;
    SDL_OWLFB_VideoData *data;

    if (!OWLFB_Available()) {
        return NULL;
    }

    device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(SDL_VideoDevice));
    data = (SDL_OWLFB_VideoData *)SDL_calloc(1, sizeof(SDL_OWLFB_VideoData));
    if (!device || !data) {
        SDL_free(data);
        SDL_free(device);
        SDL_OutOfMemory();
        return NULL;
    }

    data->fb_fd = -1;
    device->driverdata = data;
    device->VideoInit = OWLFB_VideoInit;
    device->VideoQuit = OWLFB_VideoQuit;
    device->PumpEvents = OWLFB_PumpEvents;
    device->CreateSDLWindow = OWLFB_CreateWindow;
    device->DestroyWindow = OWLFB_DestroyWindow;
    device->CreateWindowFramebuffer = SDL_OWLFB_CreateWindowFramebuffer;
    device->UpdateWindowFramebuffer = SDL_OWLFB_UpdateWindowFramebuffer;
    device->DestroyWindowFramebuffer = SDL_OWLFB_DestroyWindowFramebuffer;
    device->free = OWLFB_DeleteDevice;

    return device;
}

VideoBootStrap OWLFB_bootstrap = {
    OWLFBVID_DRIVER_NAME, "SDL OWL framebuffer video driver",
    OWLFB_CreateDevice,
    NULL
};

#endif /* SDL_VIDEO_DRIVER_OWLFB */
