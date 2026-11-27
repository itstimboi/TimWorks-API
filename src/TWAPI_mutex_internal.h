#ifndef TWAPI_MUTEX_INTERNAL_H
#define TWAPI_MUTEX_INTERNAL_H

#include "TWAPI/TWAPI_mutex.h"

struct TWAPI_Mutex
{
    TWAPI_MutexBackend backend;

    void* handle;
};

#endif