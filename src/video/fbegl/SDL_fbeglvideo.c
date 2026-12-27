/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2023 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
/* PocketOS fbdev EGL driver (see SDL_fbeglvideo.h). One fullscreen window;
 * the panel size comes from /dev/fb0; EGL gets EGL_DEFAULT_DISPLAY and a NULL
 * native window, which the PowerVR NULL window system presents through the
 * display engine (page flips inside fb0). Input comes from evdev. */
#include "../../SDL_internal.h"

#if SDL_VIDEO_DRIVER_FBEGL

#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <linux/fb.h>

#include "SDL_hints.h"
#include "../../events/SDL_events_c.h"
#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"
#ifdef SDL_INPUT_LINUXEV
#include "../../core/linux/SDL_evdev.h"
#endif

#include "SDL_fbeglvideo.h"

#define FBEGL_DRIVER_NAME "mali"

static void FBEGL_Destroy(SDL_VideoDevice *device)
{
    SDL_free(device);
}

static SDL_VideoDevice *FBEGL_Create(void)
{
    SDL_VideoDevice *device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(SDL_VideoDevice));
    if (device == NULL) {
        SDL_OutOfMemory();
        return NULL;
    }
    device->free = FBEGL_Destroy;
    device->VideoInit = FBEGL_VideoInit;
    device->VideoQuit = FBEGL_VideoQuit;
    device->GetDisplayModes = FBEGL_GetDisplayModes;
    device->SetDisplayMode = FBEGL_SetDisplayMode;
    device->CreateSDLWindow = FBEGL_CreateWindow;
    device->SetWindowSize = FBEGL_SetWindowSize;
    device->ShowWindow = FBEGL_ShowWindow;
    device->DestroyWindow = FBEGL_DestroyWindow;
    device->PumpEvents = FBEGL_PumpEvents;

    device->GL_LoadLibrary = FBEGL_GLES_LoadLibrary;
    device->GL_GetProcAddress = SDL_EGL_GetProcAddress;
    device->GL_UnloadLibrary = SDL_EGL_UnloadLibrary;
    device->GL_CreateContext = FBEGL_GLES_CreateContext;
    device->GL_MakeCurrent = FBEGL_GLES_MakeCurrent;
    device->GL_SetSwapInterval = SDL_EGL_SetSwapInterval;
    device->GL_GetSwapInterval = SDL_EGL_GetSwapInterval;
    device->GL_SwapWindow = FBEGL_GLES_SwapWindow;
    device->GL_DeleteContext = SDL_EGL_DeleteContext;
    return device;
}

VideoBootStrap FBEGL_bootstrap = {
    FBEGL_DRIVER_NAME,
    "PocketOS fbdev EGL (PowerVR GE8300)",
    FBEGL_Create
};

/* Panel size from fb0; SDL_FBEGL_SIZE=WxH overrides (bring-up on other boards). */
static void FBEGL_PanelSize(int *w, int *h)
{
    const char *env = SDL_getenv("SDL_FBEGL_SIZE");
    struct fb_var_screeninfo vi;
    int fd;

    *w = 1024;
    *h = 768;
    if (env && SDL_sscanf(env, "%dx%d", w, h) == 2 && *w > 0 && *h > 0) {
        return;
    }
    fd = open("/dev/fb0", O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        if (ioctl(fd, FBIOGET_VSCREENINFO, &vi) == 0 && vi.xres && vi.yres) {
            *w = (int)vi.xres;
            *h = (int)vi.yres;
        }
        close(fd);
    }
}

int FBEGL_VideoInit(_THIS)
{
    SDL_DisplayMode mode;
    SDL_VideoDisplay display;

    SDL_zero(mode);
    FBEGL_PanelSize(&mode.w, &mode.h);
    mode.format = SDL_PIXELFORMAT_ARGB8888;
    mode.refresh_rate = 60;

    SDL_zero(display);
    display.name = "PocketOS panel";
    display.desktop_mode = mode;
    display.current_mode = mode;
    if (SDL_AddVideoDisplay(&display, SDL_FALSE) < 0) {
        return -1;
    }

#ifdef SDL_INPUT_LINUXEV
    if (SDL_EVDEV_Init() < 0) {
        return -1;
    }
#endif
    return 0;
}

void FBEGL_VideoQuit(_THIS)
{
#ifdef SDL_INPUT_LINUXEV
    SDL_EVDEV_Quit();
#endif
}

void FBEGL_GetDisplayModes(_THIS, SDL_VideoDisplay *display)
{
    /* One mode: the panel. SDL maps fullscreen requests for other sizes to it. */
    SDL_AddDisplayMode(display, &display->current_mode);
}

int FBEGL_SetDisplayMode(_THIS, SDL_VideoDisplay *display, SDL_DisplayMode *mode)
{
    return 0;
}

int FBEGL_CreateWindow(_THIS, SDL_Window *window)
{
    SDL_VideoDisplay *display = SDL_GetDisplayForWindow(window);
    SDL_WindowData *data;

    if (window->driverdata) {
        return 0;
    }
    /* The NULL window system has a single fullscreen surface. */
    window->x = 0;
    window->y = 0;
    window->w = display->desktop_mode.w;
    window->h = display->desktop_mode.h;
    window->flags |= SDL_WINDOW_OPENGL;

    if (!_this->egl_data) {
        if (SDL_GL_LoadLibrary(NULL) < 0) {
            return -1;
        }
    }

    data = (SDL_WindowData *)SDL_calloc(1, sizeof(SDL_WindowData));
    if (data == NULL) {
        return SDL_OutOfMemory();
    }
    data->egl_surface = SDL_EGL_CreateSurface(_this, (NativeWindowType)0);
    if (data->egl_surface == EGL_NO_SURFACE) {
        SDL_free(data);
        return SDL_SetError("mali: can't create EGL window surface");
    }
    window->driverdata = data;

    SDL_SetMouseFocus(window);
    SDL_SetKeyboardFocus(window);
    return 0;
}

void FBEGL_SetWindowSize(_THIS, SDL_Window *window)
{
    /* Fixed size: tell the app it is still panel-sized. */
    SDL_VideoDisplay *display = SDL_GetDisplayForWindow(window);
    SDL_SendWindowEvent(window, SDL_WINDOWEVENT_RESIZED, display->desktop_mode.w, display->desktop_mode.h);
}

void FBEGL_ShowWindow(_THIS, SDL_Window *window)
{
    SDL_SetMouseFocus(window);
    SDL_SetKeyboardFocus(window);
}

void FBEGL_DestroyWindow(_THIS, SDL_Window *window)
{
    SDL_WindowData *data = (SDL_WindowData *)window->driverdata;

    if (data) {
        if (data->egl_surface != EGL_NO_SURFACE) {
            SDL_EGL_MakeCurrent(_this, EGL_NO_SURFACE, NULL);
            SDL_EGL_DestroySurface(_this, data->egl_surface);
        }
        SDL_free(data);
    }
    window->driverdata = NULL;
}

void FBEGL_PumpEvents(_THIS)
{
#ifdef SDL_INPUT_LINUXEV
    SDL_EVDEV_Poll();
#endif
}

int FBEGL_GLES_LoadLibrary(_THIS, const char *path)
{
    return SDL_EGL_LoadLibrary(_this, path, EGL_DEFAULT_DISPLAY, 0);
}

SDL_EGL_CreateContext_impl(FBEGL)
SDL_EGL_SwapWindow_impl(FBEGL)
SDL_EGL_MakeCurrent_impl(FBEGL)

#endif /* SDL_VIDEO_DRIVER_FBEGL */
