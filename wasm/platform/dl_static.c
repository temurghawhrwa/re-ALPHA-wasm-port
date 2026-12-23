/*
 * Static stand-in for LoadLibrary/GetProcAddress.
 *
 * The Win32 engine loads hl.dll at runtime and looks up its exports by name.
 * Browsers cannot load native modules, so the game module is linked into the
 * page and its exports are resolved here from a name table generated from
 * the game source (dl_names.inc). The engine's own loader code does not change.
 */
#include <string.h>
#include <stddef.h>

#include "quakedef.h"

#include "dl_names.inc"

#define STATIC_MODULE_HANDLE ((HMODULE)(intptr_t)0x48444C) /* "HDL" */

HMODULE LoadLibraryA(const char *name)
{
	/* Only the game module exists in this build. */
	if (name && (strstr(name, "hl.dll") || strstr(name, "valve")))
		return STATIC_MODULE_HANDLE;
	return NULL;
}

/* Classname factories (worldspawn, func_door, monster_*, ...). Generated from
 * the C++ sources by wasm/tools/gen_factories.py. */
typedef struct { const char *name; void *fn; } HlExportEntry;
extern const HlExportEntry g_HlFactoryExports[];
extern const unsigned int g_HlFactoryExportCount;

FARPROC GetProcAddress(HMODULE mod, const char *name)
{
	size_t i;

	if (mod != STATIC_MODULE_HANDLE || !name)
		return NULL;
	for (i = 0; i < STATIC_EXPORT_COUNT; ++i)
	{
		if (strcmp(g_StaticExports[i].name, name) == 0)
			return (FARPROC)g_StaticExports[i].fn;
	}
	for (i = 0; i < g_HlFactoryExportCount; ++i)
	{
		if (strcmp(g_HlFactoryExports[i].name, name) == 0)
			return (FARPROC)g_HlFactoryExports[i].fn;
	}
	return NULL;
}

BOOL FreeLibrary(HMODULE mod)
{
	return mod == STATIC_MODULE_HANDLE;
}
