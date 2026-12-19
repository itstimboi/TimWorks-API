#ifndef TWAPI_DEBUG_H
#define TWAPI_DEBUG_H

#define TWAPI_DEBUG_LEVEL_NONE    0x00000000
#define TWAPI_DEBUG_LEVEL_PRINT   0x00000001

int TWAPI_SetDebugLevel(unsigned long debugLevel);

int TWAPI_Debug_PrintNEL(char* format, ...);

int TWAPI_Debug_PrintEL(char* format, ...);

int TWAPI_ToString_Int(
    char* buffer,
    unsigned long bufferSize,
    int value
);

int TWAPI_ToString_UInt(
    char* buffer,
    unsigned long bufferSize,
    unsigned int value
);

int TWAPI_ToString_Float(
    char* buffer,
    unsigned long bufferSize,
    double value
);

int TWAPI_ToString_Double(
    char* buffer,
    unsigned long bufferSize,
    double value
);

#endif