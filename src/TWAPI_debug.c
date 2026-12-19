
#include "TWAPI/TWAPI_Debug.h"

#include <stdio.h>
#include <stdarg.h>

static unsigned long TWAPI_DebugLevel = TWAPI_DEBUG_LEVEL_PRINT;

/*
    Internal formatted output helper.

    addNewline:
        0 = Print without adding a newline.
        1 = Print and add a newline.
*/
static int TWAPI_Debug_VPrint(
    const char* format,
    va_list args,
    int addNewline
)
{
    int result;

    if (TWAPI_DebugLevel == TWAPI_DEBUG_LEVEL_NONE)
    {
        return 0;
    }

    if (format == NULL)
    {
        return 0;
    }

    result = vprintf(format, args);

    if (result < 0)
    {
        return 0;
    }

    if (addNewline)
    {
        if (putchar('\n') == EOF)
        {
            return 0;
        }
    }

    return 1;
}

/*
    Set the global TWAPI debug level.
*/
int TWAPI_SetDebugLevel(unsigned long debugLevel)
{
    if (debugLevel != TWAPI_DEBUG_LEVEL_NONE &&
        debugLevel != TWAPI_DEBUG_LEVEL_PRINT)
    {
        TWAPI_Debug_PrintEL(
            "TWAPI DEBUG: Invalid value passed to TWAPI_SetDebugLevel."
        );

        return 0;
    }

    TWAPI_DebugLevel = debugLevel;

    return 1;
}

/*
    Print without automatically adding a newline.
*/
int TWAPI_Debug_PrintNEL(char* format, ...)
{
    int result;
    va_list args;

    va_start(args, format);

    result = TWAPI_Debug_VPrint(
        format,
        args,
        0
    );

    va_end(args);

    return result;
}

/*
    Print and automatically add a newline.
*/
int TWAPI_Debug_PrintEL(char* format, ...)
{
    int result;
    va_list args;

    va_start(args, format);

    result = TWAPI_Debug_VPrint(
        format,
        args,
        1
    );

    va_end(args);

    return result;
}

/*
    Convert integer to string.
*/
int TWAPI_ToString_Int(
    char* buffer,
    unsigned long bufferSize,
    int value
)
{
    int length;

    if (buffer == NULL || bufferSize == 0)
    {
        return 0;
    }

    length = sprintf(buffer, "%d", value);

    if (length < 0 || (unsigned long)length >= bufferSize)
    {
        buffer[0] = '\0';
        return 0;
    }

    return 1;
}

/*
    Convert unsigned integer to string.
*/
int TWAPI_ToString_UInt(
    char* buffer,
    unsigned long bufferSize,
    unsigned int value
)
{
    int length;

    if (buffer == NULL || bufferSize == 0)
    {
        return 0;
    }

    length = sprintf(buffer, "%u", value);

    if (length < 0 || (unsigned long)length >= bufferSize)
    {
        buffer[0] = '\0';
        return 0;
    }

    return 1;
}

/*
    Convert float value to string.

    Float arguments are promoted to double in variadic
    functions, so double is used here.
*/
int TWAPI_ToString_Float(
    char* buffer,
    unsigned long bufferSize,
    double value
)
{
    int length;

    if (buffer == NULL || bufferSize == 0)
    {
        return 0;
    }

    length = sprintf(buffer, "%f", value);

    if (length < 0 || (unsigned long)length >= bufferSize)
    {
        buffer[0] = '\0';
        return 0;
    }

    return 1;
}

/*
    Convert double value to string.
*/
int TWAPI_ToString_Double(
    char* buffer,
    unsigned long bufferSize,
    double value
)
{
    int length;

    if (buffer == NULL || bufferSize == 0)
    {
        return 0;
    }

    length = sprintf(buffer, "%f", value);

    if (length < 0 || (unsigned long)length >= bufferSize)
    {
        buffer[0] = '\0';
        return 0;
    }

    return 1;
}
