/*
 * CD audio for the Emscripten build. Replaces cd_win.c.
 * Browsers have no CD drive; music tracks are not played.
 */
#include "quakedef.h"

void CDAudio_Stop(void) {}
void CDAudio_Pause(void) {}
void CDAudio_Resume(void) {}
void CDAudio_Play(byte track, qboolean looping) { (void)track; (void)looping; }
LONG CDAudio_MessageHandler(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	(void)hWnd; (void)uMsg; (void)wParam; (void)lParam;
	return 0;
}
void CDAudio_Update(void) {}
int CDAudio_Init(void) { return -1; }
void CDAudio_Shutdown(void) {}
