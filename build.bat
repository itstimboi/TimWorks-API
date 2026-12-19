cls

if not exist build mkdir build
if not exist lib mkdir lib

gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI.c -o build/TWAPI.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic       -Wno-stringop-overflow -Wstrict-prototypes -Wold-style-definition          -Wno-error=stringop-overflow  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_audio.c -o build/TWAPI_audio.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic       -Wno-stringop-overflow -Wstrict-prototypes -Wold-style-definition          -Wno-error=stringop-overflow  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_dsp.c -o build/TWAPI_dsp.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_framebuffer.c -o build/TWAPI_framebuffer.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_platform.c -o build/TWAPI_platform.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_window.c -o build/TWAPI_window.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_win32.c -o build/TWAPI_win32.o -Wno-long-long
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_mutex.c -o build/TWAPI_mutex.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_mutex_win32.c -o build/TWAPI_mutex_win32.o
gcc -std=c89 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2  -Isrc -Iinclude -Ithird-party-includes -c src/TWAPI_debug.c -o build/TWAPI_debug.o

ar rcs lib\libTimWorksAPI.a build\TWAPI.o build\TWAPI_audio.o build/TWAPI_debug.o build/TWAPI_dsp.o build\TWAPI_framebuffer.o build\TWAPI_platform.o build\TWAPI_window.o build\TWAPI_win32.o build\TWAPI_mutex.o build\TWAPI_mutex_win32.o

ar t lib\libTimWorksAPI.a

:: gcc -std=c11 -O3 -Wall -Wextra -pedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wstrict-aliasing -D_FORTIFY_SOURCE=2 -Isrc -Iinclude -Ithird-party-includes -c src/TW_audio.c -o build/TW_audio.o-Wno-error=missing-prototypes