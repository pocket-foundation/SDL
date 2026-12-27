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
/* PocketOS: fbdev EGL video driver for EGL stacks whose window system draws
 * straight to the panel with no native window (PowerVR "NULL" WSEGL on the
 * TrimUI Brick Pro's GE8300). Registered as "mali" because ports written for
 * muOS/Knulli expect that name. Modelled on the vivante and raspberry drivers. */
#ifndef SDL_fbeglvideo_h_
#define SDL_fbeglvideo_h_

#include "../../SDL_internal.h"
#include "../SDL_sysvideo.h"
#include "../SDL_egl_c.h"

typedef struct SDL_WindowData
{
    EGLSurface egl_surface;
} SDL_WindowData;

int FBEGL_VideoInit(_THIS);
void FBEGL_VideoQuit(_THIS);
void FBEGL_GetDisplayModes(_THIS, SDL_VideoDisplay *display);
int FBEGL_SetDisplayMode(_THIS, SDL_VideoDisplay *display, SDL_DisplayMode *mode);
int FBEGL_CreateWindow(_THIS, SDL_Window *window);
void FBEGL_SetWindowSize(_THIS, SDL_Window *window);
void FBEGL_ShowWindow(_THIS, SDL_Window *window);
void FBEGL_DestroyWindow(_THIS, SDL_Window *window);
void FBEGL_PumpEvents(_THIS);

int FBEGL_GLES_LoadLibrary(_THIS, const char *path);
SDL_GLContext FBEGL_GLES_CreateContext(_THIS, SDL_Window *window);
int FBEGL_GLES_SwapWindow(_THIS, SDL_Window *window);
int FBEGL_GLES_MakeCurrent(_THIS, SDL_Window *window, SDL_GLContext context);

#endif /* SDL_fbeglvideo_h_ */
