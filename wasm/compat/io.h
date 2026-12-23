/* POSIX shim for the MSVC <io.h> / <fcntl.h> names the engine uses. */
#ifndef WASM_COMPAT_IO_H
#define WASM_COMPAT_IO_H
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>

#define _O_APPEND  O_APPEND
#define _O_CREAT   O_CREAT
#define _O_WRONLY  O_WRONLY
#define _O_RDONLY  O_RDONLY
#define _O_TRUNC   O_TRUNC
#define _O_BINARY  0
#define _S_IREAD   S_IRUSR
#define _S_IWRITE  S_IWUSR

#define _open      open
#define _close     close
#define _read      read
#define _write     write
#define _lseek     lseek
#define _unlink    unlink
#define _access    access
#define _mkdir(p)  mkdir((p), 0777)

/* File enumeration is not available in the browser sandbox. Returning -1
 * means "no matches", which the engine already handles gracefully. */
struct _finddata_t { char name[260]; };
static inline intptr_t _findfirst(const char *spec, struct _finddata_t *d) { (void)spec; (void)d; return -1; }
static inline int _findnext(intptr_t h, struct _finddata_t *d) { (void)h; (void)d; return -1; }
static inline int _findclose(intptr_t h) { (void)h; return 0; }

#endif
