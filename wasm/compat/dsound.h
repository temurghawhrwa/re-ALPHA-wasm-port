/* DirectSound type shim. The Emscripten build never creates a DirectSound
 * buffer (pDSBuf stays NULL, so the engine takes its generic mix path),
 * but the shared sound code still needs the type names to compile. */
#ifndef WASM_COMPAT_DSOUND_H
#define WASM_COMPAT_DSOUND_H
#include <windows.h>

#define DS_OK                  0L
#define DSERR_BUFFERLOST       0x88780096L
#define DSBSTATUS_BUFFERLOST   0x00000002UL
#define DSBSTATUS_PLAYING      0x00000001UL
#define DSBPLAY_LOOPING        0x00000001UL
typedef DWORD *LPDWORD;


typedef struct IDirectSoundBuffer IDirectSoundBuffer;
typedef IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;

struct IDirectSoundBuffer {
    struct {
        HRESULT (*Lock)(void *self, DWORD off, DWORD bytes, void **p1, DWORD *n1,
                        void **p2, DWORD *n2, DWORD flags);
        HRESULT (*Unlock)(void *self, void *p1, DWORD n1, void *p2, DWORD n2);
        HRESULT (*GetStatus)(void *self, DWORD *status);
        HRESULT (*Play)(void *self, DWORD r1, DWORD prio, DWORD flags);
        HRESULT (*Stop)(void *self);
        HRESULT (*Restore)(void *self);
        HRESULT (*GetCurrentPosition)(void *self, DWORD *play, DWORD *write);
    } *lpVtbl;
};

#endif
