/* Force-included into every Emscripten translation unit (-include).
 * Maps MSVC CRT names to their POSIX equivalents. */
#ifndef WASM_MSVC_COMPAT_H
#define WASM_MSVC_COMPAT_H
#include <strings.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define _stricmp   strcasecmp
#define stricmp    strcasecmp
#define strnicmp   strncasecmp
#ifndef __cplusplus
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#endif
#define _strnicmp  strncasecmp
#define _clearfp() ((void)0)
#define _strdup    strdup
#define _stricoll  strcasecmp
#define _itoa(v, buf, base) (sprintf((buf), ((base) == 16 ? "%x" : "%d"), (v)), (buf))
#define _fileno    fileno
#define _snprintf  snprintf
#define _vsnprintf vsnprintf

#endif
