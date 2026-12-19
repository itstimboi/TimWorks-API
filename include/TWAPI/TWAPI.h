#ifndef TWAPI_H
#define TWAPI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "TWAPI_audio.h"
#include "TWAPI_debug.h"
#include "TWAPI_dsp.h"
#include "TWAPI_framebuffer.h"
#include "TWAPI_mutex.h"
#include "TWAPI_platform.h"
#include "TWAPI_window.h"

int TWAPI_Init( void );
void TWAPI_ShutDown( void );

#ifdef __cplusplus
}
#endif

#endif