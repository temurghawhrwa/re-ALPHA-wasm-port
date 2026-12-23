/*
 * Windows API calls that the engine still makes from shared code. The browser
 * has no window handle or cursor-position API, so these report neutral values.
 */
#include <stdio.h>
#include "quakedef.h"

HWND GetActiveWindow(void) { return NULL; }

int MessageBoxA(HWND hwnd, const char *text, const char *caption, unsigned int type)
{
	(void)hwnd; (void)type;
	fprintf(stderr, "%s: %s\n", caption ? caption : "", text ? text : "");
	return 1;
}

BOOL GetCursorPos(POINT *pt)
{
	if (pt) { pt->x = 0; pt->y = 0; }
	return TRUE;
}

BOOL SetCursorPos(int x, int y)
{
	(void)x; (void)y;
	return TRUE;
}
