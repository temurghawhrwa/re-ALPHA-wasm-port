/*
 * System layer for the Emscripten build. Replaces sys_win.c.
 *
 * Responsibilities: process entry (main), the frame loop (driven by
 * requestAnimationFrame through emscripten_set_main_loop), timing, file I/O on
 * the in-memory filesystem, console output, and no-op stubs for the Win32
 * dedicated-server console.
 */
#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "quakedef.h"
#include "host.h"
#include "sys.h"
#include "glquake.h"

void Host_Shutdown(void);
void COM_InitArgv(int argc, char **argv);

#define SYS_MAX_FILE_HANDLES 64

static FILE *g_FileHandles[SYS_MAX_FILE_HANDLES];
static double g_StartTime = 0.0;
static int g_Initialised = 0;

static int g_IsDedicated = 0;

void Sys_Init(void)
{
	Sys_InitFloatTime();
}

__declspec(noreturn) void Sys_Error(const char *error, ...)
{
	char text[2048];
	va_list argptr;

	va_start(argptr, error);
	vsnprintf(text, sizeof(text), error, argptr);
	va_end(argptr);

	fprintf(stderr, "Sys_Error: %s\n", text);
	Sys_Printf("Sys_Error: %s\n", text);
	exit(1);
}

/* -------------------------------------------------------------------------- */
/* Timing                                                                     */
/* -------------------------------------------------------------------------- */

void Sys_InitFloatTime(void)
{
	g_StartTime = emscripten_get_now() / 1000.0;
}

double Sys_FloatTime(void)
{
	return emscripten_get_now() / 1000.0 - g_StartTime;
}

void Sys_Sleep(void)
{
	/* The browser drives the loop with requestAnimationFrame; nothing to sleep. */
}

DWORD Sys_MSleep(DWORD dwMilliseconds)
{
	(void)dwMilliseconds;
	return 0;
}

DWORD Sys_WaitMessage(DWORD timeout_ms)
{
	(void)timeout_ms;
	return 0;
}

/* -------------------------------------------------------------------------- */
/* Console and printing                                                       */
/* -------------------------------------------------------------------------- */

int Sys_Printf(char *fmt, ...)
{
	char text[2048];
	va_list argptr;
	int n;

	va_start(argptr, fmt);
	n = vsnprintf(text, sizeof(text), fmt, argptr);
	va_end(argptr);

	fputs(text, stdout); /* shows in the browser console */
	return n;
}

char *Sys_ConsoleInput(void)
{
	return NULL; /* the in-game console takes keyboard input directly */
}

void Con_EchoCharacter(int ch)
{
	(void)ch;
}

void Sys_SetupDedicated(int hfile, int hparent, int hchild)
{
	(void)hfile; (void)hparent; (void)hchild;
}

void Sys_CleanupDedicated(void)
{
}

char Sys_InitConProc(HANDLE hFileParam, HANDLE hParentParam, HANDLE hChildParam)
{
	(void)hFileParam; (void)hParentParam; (void)hChildParam;
	return 0;
}

BOOL Sys_SetConProcEvent(void) { return 0; }
BOOL Sys_GetConsoleHeight(DWORD *height) { if (height) *height = 0; return 0; }
BOOL Sys_SetConsoleHeight(int height) { (void)height; return 0; }
BOOL Sys_ReadConsoleOutput(LPSTR out, int start_line, int end_line)
{
	(void)out; (void)start_line; (void)end_line;
	return 0;
}
int Sys_WriteConsoleInput(char *text) { (void)text; return 0; }
BOOL Sys_ResizeConsoleBuffer(HANDLE h, int width, int height) { (void)h; (void)width; (void)height; return 0; }
LPVOID Sys_MapViewOfFile(HANDLE h) { (void)h; return NULL; }
BOOL Sys_UnmapViewOfFile(LPCVOID p) { (void)p; return 0; }

/* Called from the Win32 video code; no window-lock state exists in the browser. */
void VID_ForceLockState(void) {}
void VID_ForceUnlockedAndReturnState(void) {}

/* -------------------------------------------------------------------------- */
/* Memory                                                                     */
/* -------------------------------------------------------------------------- */

int Sys_SetMemoryProtection(void *address, size_t size)
{
	(void)address; (void)size;
	return 1;
}

/* -------------------------------------------------------------------------- */
/* File I/O (MEMFS / preloaded game data)                                     */
/* -------------------------------------------------------------------------- */

static int Sys_AllocFileHandle(void)
{
	int handle;

	for (handle = 1; handle < SYS_MAX_FILE_HANDLES; ++handle)
	{
		if (!g_FileHandles[handle])
			return handle;
	}
	Sys_Error("out of handles");
	return -1;
}

/* -------------------------------------------------------------------------- */
/* Case-insensitive lookup                                                    */
/* -------------------------------------------------------------------------- */

/* The original engine ran on Windows, where file names ignore case
 * ("valve.rc" matches "Valve.RC", "sound/weapons" matches "sound/WEAPONS").
 * The in-browser filesystem is case-sensitive, so a path that does not exist
 * exactly is resolved one component at a time against the directory listing.
 * Returns 1 and writes the real path into out on success. */
static int Sys_ResolvePath(const char *in, char *out, size_t outsize)
{
	struct stat st;
	char cur[1024] = "";
	const char *p = in;

	if (stat(in, &st) == 0)
	{
		snprintf(out, outsize, "%s", in);
		return 1;
	}

	while (*p)
	{
		const char *end = strchr(p, '/');
		size_t len = end ? (size_t)(end - p) : strlen(p);
		char comp[256];
		char candidate[1024];
		int found = 0;

		if (len == 0)
		{
			p = end ? end + 1 : p + strlen(p);
			continue;
		}
		if (len >= sizeof(comp))
			return 0;
		memcpy(comp, p, len);
		comp[len] = '\0';

		snprintf(candidate, sizeof(candidate), "%s/%s", cur, comp);
		if (stat(candidate, &st) != 0)
		{
			DIR *dir = opendir(cur[0] ? cur : "/");
			struct dirent *ent;

			if (dir)
			{
				while ((ent = readdir(dir)) != NULL)
				{
					if (strcasecmp(ent->d_name, comp) == 0)
					{
						snprintf(candidate, sizeof(candidate), "%s/%s", cur, ent->d_name);
						found = 1;
						break;
					}
				}
				closedir(dir);
			}
			if (!found)
				return 0;
		}

		snprintf(cur, sizeof(cur), "%s", candidate);
		p = end ? end + 1 : p + len;
	}

	if (cur[0] == '\0' || stat(cur, &st) != 0)
		return 0;
	snprintf(out, outsize, "%s", cur);
	return 1;
}

int Sys_FileLength(FILE *stream)
{
	long current_pos = ftell(stream);
	long file_size;

	fseek(stream, 0, SEEK_END);
	file_size = ftell(stream);
	fseek(stream, current_pos, SEEK_SET);
	return (int)file_size;
}

int Sys_FileOpenRead(char *filename, int *handle_out)
{
	int handle = Sys_AllocFileHandle();
	FILE *fp = fopen(filename, "rb");
	int size;

	if (!fp)
	{
		char resolved[1024];
		if (Sys_ResolvePath(filename, resolved, sizeof(resolved)))
			fp = fopen(resolved, "rb");
	}

	if (fp)
	{
		g_FileHandles[handle] = fp;
		*handle_out = handle;
		size = Sys_FileLength(fp);
	}
	else
	{
		size = -1;
		*handle_out = -1;
	}
	return size;
}

int Sys_FileOpenWrite(char *filename)
{
	int handle = Sys_AllocFileHandle();
	FILE *fp = fopen(filename, "wb");

	if (!fp)
		return -1;
	g_FileHandles[handle] = fp;
	return handle;
}

void Sys_FileClose(int handle)
{
	if (handle > 0 && handle < SYS_MAX_FILE_HANDLES && g_FileHandles[handle])
	{
		fclose(g_FileHandles[handle]);
		g_FileHandles[handle] = NULL;
	}
}

void Sys_FileSeek(int handle, int offset)
{
	if (handle > 0 && handle < SYS_MAX_FILE_HANDLES && g_FileHandles[handle])
		fseek(g_FileHandles[handle], offset, SEEK_SET);
}

size_t Sys_FileRead(int handle, void *buffer, size_t count)
{
	if (handle <= 0 || handle >= SYS_MAX_FILE_HANDLES || !g_FileHandles[handle])
		return 0;
	return fread(buffer, 1, count, g_FileHandles[handle]);
}

size_t Sys_FileWrite(int handle, void *buffer, size_t count)
{
	if (handle <= 0 || handle >= SYS_MAX_FILE_HANDLES || !g_FileHandles[handle])
		return 0;
	return fwrite(buffer, 1, count, g_FileHandles[handle]);
}

int Sys_FileTime(char *filename)
{
	struct stat st;
	char resolved[1024];
	if (stat(filename, &st) != 0)
	{
		if (!Sys_ResolvePath(filename, resolved, sizeof(resolved)) || stat(resolved, &st) != 0)
			return -1;
	}
	return (int)st.st_mtime;
}

int Sys_mkdir(char *path)
{
	return mkdir(path, 0777);
}

/* -------------------------------------------------------------------------- */
/* Messages and quit                                                          */
/* -------------------------------------------------------------------------- */

int Sys_PumpMessages(void)
{
	/* Input and window events are pumped by Sys_SendKeyEvents (sdl_video.c). */
	return 1;
}

void Sys_Quit(void)
{
	Host_Shutdown();
	emscripten_cancel_main_loop();
	exit(0);
}

/* -------------------------------------------------------------------------- */
/* Frame loop                                                                 */
/* -------------------------------------------------------------------------- */

static double g_OldTime;

static void Sys_MainLoopIteration(void)
{
	double curtime = Sys_FloatTime();
	double frametime = curtime - g_OldTime;

	g_OldTime = curtime;
	Host_Frame((float)frametime);
}

int main(void)
{
	/* Arguments are fixed because a plain main() keeps the entry point exported;
	 * Emscripten renames main(argc, argv). Sound uses Web Audio (snd_web.c). */
	static char cwd[1024] = "/";
	static char *args[] = { "enginegl", NULL };
	size_t heapsize = 0x4000000; /* 64 MB; the engine grows its own heaps */
	void *membase;

	COM_InitArgv(2, args);

	membase = malloc(heapsize);
	if (!membase)
		Sys_Error("Not enough memory for heap");

	Sys_InitFloatTime();
	Sys_Init();

	host_parms.basedir = cwd;
	host_parms.cachedir = NULL;
	host_parms.argc = com_argc;
	host_parms.argv = com_argv;
	host_parms.membase = membase;
	host_parms.memsize = (int)heapsize;

	Host_Init(&host_parms);
	LoadEntityDLLs(host_parms.basedir);

	g_OldTime = Sys_FloatTime();
	emscripten_set_main_loop(Sys_MainLoopIteration, 0, 1);
	return 0;
}
