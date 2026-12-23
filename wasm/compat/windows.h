/* Minimal Win32 type shim for the Emscripten build.
 * The engine only needs a handful of Win32 typedefs; the platform
 * functions that use real Win32 APIs are replaced in wasm/platform/. */
#ifndef WASM_COMPAT_WINDOWS_H
#define WASM_COMPAT_WINDOWS_H
#include <stdint.h>
#include <stddef.h>

#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE 1
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif

typedef int BOOL;
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef long LONG;
typedef unsigned int UINT;
typedef void *HANDLE;
typedef void *HWND;
typedef void *HDC;
typedef void *HGLRC;
typedef void *HINSTANCE;
typedef void *HMODULE;
typedef void *HICON;
typedef void *HCURSOR;
typedef void *HBRUSH;
typedef void *HMENU;
typedef void *HGDIOBJ;
typedef long LRESULT;
typedef unsigned int WPARAM;
typedef long LPARAM;
typedef const char *LPCSTR;
typedef char *LPSTR;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef int HRESULT;

typedef struct tagPOINT { LONG x; LONG y; } POINT;
typedef struct tagRECT { LONG left, top, right, bottom; } RECT;


typedef void *FARPROC;
typedef unsigned long ULONG_PTR;
typedef struct _PIXELFORMATDESCRIPTOR { WORD nSize; WORD nVersion; DWORD dwFlags; BYTE iPixelType; BYTE cColorBits; BYTE cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift, cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits, cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved; DWORD dwLayerMask, dwVisibleMask, dwDamageMask; } PIXELFORMATDESCRIPTOR;
#define PFD_DRAW_TO_WINDOW 0x00000004
#define PFD_SUPPORT_OPENGL 0x00000020
#define PFD_DOUBLEBUFFER   0x00000001
#define PFD_TYPE_RGBA      0
#define PFD_MAIN_PLANE     0
typedef struct _MEMORY_BASIC_INFORMATION { void *BaseAddress; void *AllocationBase; DWORD AllocationProtect; size_t RegionSize; DWORD State; DWORD Protect; DWORD Type; } MEMORY_BASIC_INFORMATION;
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
typedef struct _WIN32_FIND_DATAA { DWORD dwFileAttributes; char cFileName[MAX_PATH]; } WIN32_FIND_DATA;
#define WIN32_FIND_DATA WIN32_FIND_DATA
/* No filesystem enumeration or VM queries in the browser: report "not found". */
static inline HANDLE FindFirstFile(const char *n, WIN32_FIND_DATA *d) { (void)n; (void)d; return INVALID_HANDLE_VALUE; }
static inline BOOL FindNextFile(HANDLE h, WIN32_FIND_DATA *d) { (void)h; (void)d; return 0; }
static inline BOOL FindClose(HANDLE h) { (void)h; return 1; }
static inline BOOL VirtualQuery(const void *a, MEMORY_BASIC_INFORMATION *m, size_t n) { (void)a; (void)m; (void)n; return 0; }
HMODULE LoadLibraryA(const char *name);
#include <stdlib.h>
#define GMEM_FIXED 0x0000
#define GMEM_ZEROINIT 0x0040
typedef void *HGLOBAL;
static inline HGLOBAL GlobalAlloc(unsigned int flags, size_t n) { return (flags & GMEM_ZEROINIT) ? calloc(1, n) : malloc(n); }
static inline void *GlobalLock(HGLOBAL h) { return h; }
static inline BOOL GlobalUnlock(HGLOBAL h) { (void)h; return 1; }
static inline HGLOBAL GlobalFree(HGLOBAL h) { free(h); return 0; }
HWND GetActiveWindow(void);
#define MB_OK 0
int MessageBoxA(HWND hwnd, const char *text, const char *caption, unsigned int type);
FARPROC GetProcAddress(HMODULE mod, const char *name);
BOOL FreeLibrary(HMODULE mod);
BOOL GetCursorPos(POINT *pt);
BOOL SetCursorPos(int x, int y);

#define WINAPI
#define CALLBACK
#define APIENTRY
#define __stdcall
#define DLLEXPORT


#endif
