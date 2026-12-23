/*
 * Video and input for the Emscripten build. Replaces gl_vidnt.c and in_win.c.
 *
 * The window and GL context come from SDL2 (Emscripten's SDL port renders into
 * a WebGL canvas). Keyboard and mouse events are polled once per frame and
 * forwarded to the engine's Key_Event / mouse-look code, as the Win32 build
 * did from its window procedure.
 */
#include <SDL.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdio.h>
#include <string.h>

#include "quakedef.h"
#include "glquake.h"
#include "keys.h"
#include "in.h"
#include "cvar.h"
#include "cmd.h"
#include "client.h"

extern cvar_t sensitivity;
extern cvar_t m_yaw;
extern cvar_t m_pitch;
extern cvar_t lookspring;
extern kbutton_t in_mlook;
extern kbutton_t in_strafe;
extern cvar_t m_side;
extern float cl_viewangles[3];
void V_StopPitchDrift(void);

BINDTEXFUNCPTR bindTexFunc;

/* Globals that lived in the Win32 files this module replaces. */
viddef_t vid;
int glx, gly, glwidth, glheight;
int window_center_x, window_center_y;
float gldepthmin, gldepthmax;
const char *gl_renderer;
const char *gl_vendor;
const char *gl_version;
const char *gl_extensions;
int vid_skip_swap;
int vid_view_width;
char Buffer[1024];
int cl_paused;

cvar_t sensitivity = { "sensitivity", "3", true, false };
cvar_t m_pitch = { "m_pitch", "0.022", true, false };
cvar_t m_yaw = { "m_yaw", "0.022" };
cvar_t m_side = { "m_side", "0.8" };
cvar_t lookstrafe = { "lookstrafe", "0", true, false };
cvar_t lookspring = { "lookspring", "0", true, false };
cvar_t _windowed_mouse = { "_windowed_mouse", "1" };
/* The ztrick path uses a reversed depth range (zNear > zFar), which WebGL
 * rejects. Off here; the normal depth path is used instead. */
cvar_t gl_ztrick = { "gl_ztrick", "0" };


BOOL IN_DeactivateMouse(void);
BOOL IN_ActivateMouse(void);
void SNDDMA_Resume(void);

static SDL_Window *g_Window = NULL;
static SDL_GLContext g_GLContext = NULL;
static int g_WindowWidth = 640;
static int g_WindowHeight = 480;

/* Backing-store size chosen by the page (RA_SetBackbuffer). The engine still
 * lays out in 640x480; g_UiScale and the offsets map that into the store. */
static int g_BackWidth = 640;
static int g_BackHeight = 480;
static float g_UiScale = 1.0f;
/* Set by the page: fit mode on a tab wider than 4:3 (widescreen 3D). */
static int g_Widescreen = 0;
static int g_UiOfsX = 0;
static int g_UiOfsY = 0;
static int g_MouseActive = 0;
/* Mouse sensitivity from the page slider. Applied once the engine has registered
 * its cvars (IN_RegisterCvars), and live after that. */
static float g_SensPending = 3.0f;
static int g_SensHave = 0;
static int g_SensReady = 0;
static int g_MouseDx = 0;
static int g_MouseDy = 0;

typedef struct vmode_s
{
	int width;
	int height;
	int bpp;
	int refresh;
} vmode_t;

static vmode_t g_Mode = { 640, 480, 32, 60 };

/* -------------------------------------------------------------------------- */
/* Key mapping: SDL keycodes to the engine's Quake key numbers                */
/* -------------------------------------------------------------------------- */

static int MapKey(SDL_Keycode sym)
{
	if (sym >= SDLK_a && sym <= SDLK_z)
		return (int)sym; /* engine uses lowercase ASCII for letters */
	if (sym >= SDLK_0 && sym <= SDLK_9)
		return (int)sym;

	switch (sym)
	{
	case SDLK_TAB: return K_TAB;
	case SDLK_RETURN: case SDLK_KP_ENTER: return K_ENTER;
	case SDLK_ESCAPE: return K_ESCAPE;
	case SDLK_SPACE: return K_SPACE;
	case SDLK_BACKSPACE: return K_BACKSPACE;
	case SDLK_UP: return K_UPARROW;
	case SDLK_DOWN: return K_DOWNARROW;
	case SDLK_LEFT: return K_LEFTARROW;
	case SDLK_RIGHT: return K_RIGHTARROW;
	case SDLK_LALT: case SDLK_RALT: return K_ALT;
	case SDLK_LCTRL: case SDLK_RCTRL: return K_CTRL;
	case SDLK_LSHIFT: case SDLK_RSHIFT: return K_SHIFT;
	case SDLK_F1: return K_F1;
	case SDLK_F2: return K_F2;
	case SDLK_F3: return K_F3;
	case SDLK_F4: return K_F4;
	case SDLK_F5: return K_F5;
	case SDLK_F6: return K_F6;
	case SDLK_F7: return K_F7;
	case SDLK_F8: return K_F8;
	case SDLK_F9: return K_F9;
	case SDLK_F10: return K_F10;
	case SDLK_F11: return K_F11;
	case SDLK_F12: return K_F12;
	case SDLK_INSERT: return K_INS;
	case SDLK_DELETE: return K_DEL;
	case SDLK_PAGEDOWN: return K_PGDN;
	case SDLK_PAGEUP: return K_PGUP;
	case SDLK_HOME: return K_HOME;
	case SDLK_END: return K_END;
	case SDLK_PAUSE: return K_PAUSE;
	case SDLK_BACKQUOTE: return '`';
	case SDLK_MINUS: return '-';
	case SDLK_EQUALS: return '=';
	case SDLK_LEFTBRACKET: return '[';
	case SDLK_RIGHTBRACKET: return ']';
	case SDLK_BACKSLASH: return '\\';
	case SDLK_SEMICOLON: return ';';
	case SDLK_QUOTE: return '\'';
	case SDLK_COMMA: return ',';
	case SDLK_PERIOD: return '.';
	case SDLK_SLASH: return '/';
	default: return 0;
	}
}

/* -------------------------------------------------------------------------- */
/* Event pump (called once per frame from the engine)                         */
/* -------------------------------------------------------------------------- */

void Sys_SendKeyEvents(void)
{
	SDL_Event ev;

	while (SDL_PollEvent(&ev))
	{
		switch (ev.type)
		{
		case SDL_KEYDOWN:
		case SDL_KEYUP:
		{
			int key;
			if (ev.key.repeat)
				break;
			key = MapKey(ev.key.keysym.sym);
			if (key)
				Key_Event(key, ev.type == SDL_KEYDOWN);
			break;
		}
		case SDL_MOUSEMOTION:
			if (g_MouseActive)
			{
				g_MouseDx += ev.motion.xrel;
				g_MouseDy += ev.motion.yrel;
			}
			break;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
		{
			int key = 0;
			switch (ev.button.button)
			{
			case SDL_BUTTON_LEFT: key = K_MOUSE1; break;
			case SDL_BUTTON_RIGHT: key = K_MOUSE2; break;
			case SDL_BUTTON_MIDDLE: key = K_MOUSE3; break;
			}
			/* Browser requires a user gesture for pointer lock */
			if (ev.type == SDL_MOUSEBUTTONDOWN)
				IN_ActivateMouse();
			if (key)
				Key_Event(key, ev.type == SDL_MOUSEBUTTONDOWN);
			break;
		}
		case SDL_MOUSEWHEEL:
			if (ev.wheel.y > 0) { Key_Event(K_MWHEELUP, 1); Key_Event(K_MWHEELUP, 0); }
			else if (ev.wheel.y < 0) { Key_Event(K_MWHEELDOWN, 1); Key_Event(K_MWHEELDOWN, 0); }
			break;
		case SDL_QUIT:
			Sys_Quit();
			break;
		default:
			break;
		}
	}
}

/* -------------------------------------------------------------------------- */
/* Video                                                                      */
/* -------------------------------------------------------------------------- */

FARPROC CheckTextureExtensions(void);

/* The engine numbers its textures itself (texture_extension_number) and binds
 * them without glGenTextures. Emscripten's legacy GL only knows names created by
 * glGenTextures, so a bind to any other number binds nothing and every later
 * glTexImage2D fails with "no texture bound". Create the WebGL texture for a
 * number the first time it is bound. */
EM_JS(void, ra_EnsureTextureName, (int id), {
  if (id > 0 && !GL.textures[id]) {
    GL.textures[id] = GLctx.createTexture();
  }
});

static void RA_BindTexture(GLenum target, GLuint texnum)
{
	ra_EnsureTextureName((int)texnum);
	glBindTexture(target, texnum);
}

void GL_Init(void)
{
	bindTexFunc = RA_BindTexture;
	gl_vendor = (const char *)glGetString(GL_VENDOR);
	gl_renderer = (const char *)glGetString(GL_RENDERER);
	gl_version = (const char *)glGetString(GL_VERSION);
	gl_extensions = (const char *)glGetString(GL_EXTENSIONS);

	Con_DPrintf("GL_VENDOR: %s\n", gl_vendor);
	Con_DPrintf("GL_RENDERER: %s\n", gl_renderer);
	Con_DPrintf("GL_VERSION: %s\n", gl_version);
	Con_DPrintf("GL_EXTENSIONS: %s\n", gl_extensions);

	CheckTextureExtensions();

	/* Same startup state as gl_vidnt.c GL_Init. The engine toggles these in
	 * many places and expects them to be on by default; without
	 * GL_TEXTURE_2D the world draws untextured. */
	glClearColor(1.0f, 0.0f, 0.0f, 0.0f);
	glCullFace(GL_FRONT);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_ALPHA_TEST);
	glAlphaFunc(GL_GREATER, 0.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glShadeModel(GL_FLAT);

	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

	Cvar_RegisterVariable(&gl_ztrick);
	Cvar_RegisterVariable(&_windowed_mouse);
}

FARPROC CheckTextureExtensions(void)
{
	/* Multitexture is not used; the renderer falls back to single-texture passes. */
	return NULL;
}

void GL_EndRendering(void)
{
	SDL_GL_SwapWindow(g_Window);
}

void GL_ErrorString_Null(void) {}

/* Pixel transfer scaling is not supported by the legacy GL emulation. */
void glPixelTransferf(GLenum pname, GLfloat param) { (void)pname; (void)param; }
/* Buffer selection is not supported by the legacy GL emulation, which throws on
 * these. The browser canvas has one drawable, so the calls are no-ops. The
 * loading-disc path (Draw_BeginDisc) calls glDrawBuffer during every file load
 * and would otherwise abort the engine. */
void glDrawBuffer(GLenum mode) { (void)mode; }
void glReadBuffer(GLenum mode) { (void)mode; }

void VID_GetWindowSize(int *x, int *y, int *width, int *height)
{
	if (x) *x = 0;
	if (y) *y = 0;
	if (width) *width = g_WindowWidth;
	if (height) *height = g_WindowHeight;
}

static void VID_ApplyViewDef(void)
{
	glx = 0;
	gly = 0;
	glwidth = g_WindowWidth;
	glheight = g_WindowHeight;
	vid_view_width = g_WindowWidth;
	window_center_x = g_WindowWidth / 2;
	window_center_y = g_WindowHeight / 2;
	gldepthmin = 0.0f;
	gldepthmax = 0.5f;
	vid.width = g_WindowWidth;
	vid.height = g_WindowHeight;
	vid.rowbytes = vid.width;
	vid.aspect = (float)vid.height / (float)vid.width * 1.0f;
	vid.numpages = 2;
	vid.recalc_refdef = 1;
	vid.conwidth = vid.width;
	vid.conheight = vid.height;
	vid.conrowbytes = vid.conwidth;
	vid.maxwarpwidth = 320;
	vid.maxwarpheight = 200;
}

/* The largest 4:3 rectangle inside the backing store holds the 640x480 layout.
 * The rest of the store stays black. At 640x480 this is the identity. */
static void RA_ApplyBackbuffer(void)
{
	float sx = (float)g_BackWidth / 640.0f;
	float sy = (float)g_BackHeight / 480.0f;
	float s = (sx < sy) ? sx : sy;
	int uiw, uih;

	if (s <= 0.0f)
		s = 1.0f;
	uiw = (int)(640.0f * s + 0.5f);
	uih = (int)(480.0f * s + 0.5f);
	g_UiScale = s;
	g_UiOfsX = (g_BackWidth - uiw) / 2;
	g_UiOfsY = (g_BackHeight - uih) / 2;
	emscripten_set_canvas_element_size("#canvas", g_BackWidth, g_BackHeight);
}

/* Exported to the page (see EXPORTED_FUNCTIONS in CMakeLists.txt). */
void RA_SetWidescreen(int on)
{
	g_Widescreen = on ? 1 : 0;
}

static int RA_WideActive(void)
{
	/* Only when the store is wider than 4:3. A taller tab keeps the 4:3 view. */
	return g_Widescreen && (g_BackWidth * 3 > g_BackHeight * 4);
}

int RA_WideView(void)
{
	return RA_WideActive();
}

void RA_SetBackbuffer(int width, int height)
{
	if (width < 320 || height < 240)
	{
		width = 640;
		height = 480;
	}
	if (width > 4096)
		width = 4096;
	if (height > 4096)
		height = 4096;
	g_BackWidth = width;
	g_BackHeight = height;
	RA_ApplyBackbuffer();
}

#ifdef glViewport
#undef glViewport
#endif
/* Engine viewports are in 640x480 units. Map them into the backing store. */
void RA_Viewport(int x, int y, int w, int h)
{
	int ox = g_UiOfsX + (int)((float)x * g_UiScale + 0.5f);
	int oy = g_UiOfsY + (int)((float)y * g_UiScale + 0.5f);
	int ow = (int)((float)w * g_UiScale + 0.5f);
	int oh = (int)((float)h * g_UiScale + 0.5f);

	if (ow < 1)
		ow = 1;
	if (oh < 1)
		oh = 1;
	glViewport(ox, oy, ow, oh);
}

/* Engine rectangle x,y,w,h in 640x480 units (y from the bottom, as GL). The
 * widescreen 3D view takes the full width of the store and keeps the same
 * vertical placement as the 4:3 layout. Returns the pixel aspect to project with. */
float RA_WorldViewport(int x, int y, int w, int h)
{
	int oy, oh;

	if (!RA_WideActive())
	{
		RA_Viewport(x, y, w, h);
		return (float)w / (float)h;
	}
	oy = g_UiOfsY + (int)((float)y * g_UiScale + 0.5f);
	oh = (int)((float)h * g_UiScale + 0.5f);
	if (oh < 1)
		oh = 1;
	glViewport(0, oy, g_BackWidth, oh);
	return (float)g_BackWidth / (float)oh;
}

int VID_Init(void)
{
	if (SDL_Init(SDL_INIT_VIDEO) != 0)
	{
		Sys_Error("SDL_Init failed: %s", SDL_GetError());
		return 0;
	}

	/* The engine lays out its 2D UI for a fixed 640x480 drawing area. The page
	 * scales the canvas with CSS (shell.html), so the size never changes here. */

	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

	g_Window = SDL_CreateWindow("Half-Life Alpha",
		SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		g_WindowWidth, g_WindowHeight,
		SDL_WINDOW_OPENGL);
	if (!g_Window)
		Sys_Error("Could not create window: %s", SDL_GetError());

	RA_ApplyBackbuffer();

	g_GLContext = SDL_GL_CreateContext(g_Window);
	if (!g_GLContext)
		Sys_Error("Could not create GL context: %s", SDL_GetError());

	VID_ApplyViewDef();
	/* The renderer's texture binding pointer is set in GL_Init; the engine
	 * starts loading textures right after VID_Init, so it must run here. */
	GL_Init();
	return 1;
}

void VID_Shutdown(void)
{
	if (g_GLContext)
	{
		SDL_GL_DeleteContext(g_GLContext);
		g_GLContext = NULL;
	}
	if (g_Window)
	{
		SDL_DestroyWindow(g_Window);
		g_Window = NULL;
	}
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void VID_Shutdown_Stub(void) {}

int VID_SetMode(int modenum)
{
	(void)modenum;
	return 1;
}

int VID_SetWindowedMode(int modenum) { (void)modenum; return 1; }
int VID_SetFullscreenMode(int modenum) { (void)modenum; return 1; }
int VID_UpdateWindowStatus(void) { return 1; }
BOOL VID_CenterWindow(HWND hWnd, int width, int height) { (void)hWnd; (void)width; (void)height; return 1; }

int VID_NumModes(void) { return 1; }

vmode_t *VID_GetModePtr(int modenum)
{
	(void)modenum;
	return &g_Mode;
}

char *VID_GetModeDescription(int modenum)
{
	static char desc[32];
	(void)modenum;
	snprintf(desc, sizeof(desc), "%dx%d", g_Mode.width, g_Mode.height);
	return desc;
}

char *VID_GetModeDescription2(int modenum) { return VID_GetModeDescription(modenum); }

void VID_DescribeCurrentMode_f(void) { Con_Printf("%s\n", VID_GetModeDescription(0)); }
void VID_NumModes_f(void) { Con_Printf("1 mode\n"); }
void VID_DescribeMode_f(void) { Con_Printf("%s\n", VID_GetModeDescription(0)); }
void VID_DescribeModes_f(void) { Con_Printf("%s\n", VID_GetModeDescription(0)); }

BOOL VID_TakeSnapshot(LPCSTR lpFileName) { (void)lpFileName; return FALSE; }
BOOL VID_WriteBuffer(const char *filename) { (void)filename; return FALSE; }

int VID_MenuKey(int key) { return key; }
void VID_MenuDraw(void) {}
void VID_ShiftPalette(void) {}
void VID_HandlePause(void) {}
void VID_HandlePause2(void) {}
void VID_LockBuffer(void) {}
void VID_UnlockBuffer(void) {}
void VID_ForceLockState2(void) {}
int VID_Stub_ReturnZero(void) { return 0; }
void D_BeginDirectRect(void) {}
void D_EndDirectRect(void) {}

/* -------------------------------------------------------------------------- */
/* Mouse and joystick                                                         */
/* -------------------------------------------------------------------------- */

/* Build stamp. The page compares this with its own copy to detect a stale
 * cached engine. Update both when shipping a new build. */
#define RA_BUILD_ID "ra-2026-12-23-1"

const char *RA_BuildId(void)
{
	return RA_BUILD_ID;
}

/* Corner console messages (con_notify), set from the page checkbox. Like the
 * sensitivity value it is applied once the cvars exist, and queued after the
 * startup scripts so a saved config.cfg cannot override it. */
static int g_ConNotifyPending = 1;
static int g_ConNotifyHave = 0;

/* Exported to the page (see EXPORTED_FUNCTIONS in CMakeLists.txt). */
void RA_SetConNotify(int on)
{
	g_ConNotifyPending = on ? 1 : 0;
	g_ConNotifyHave = 1;
}

/* Exported to the page (see EXPORTED_FUNCTIONS in CMakeLists.txt). */
void RA_SetSensitivity(float value)
{
	if (value < 0.1f)
		value = 0.1f;
	g_SensPending = value;
	g_SensHave = 1;
	if (g_SensReady)
		Cvar_SetValue("sensitivity", value);
}

int IN_RegisterCvars(void)
{
	Cvar_RegisterVariable(&sensitivity);
	g_SensReady = 1;
	if (g_SensHave)
	{
		char cmdbuf[64];

		Cvar_SetValue("sensitivity", g_SensPending);
		/* Saved config.cfg and valve.rc run after this and can set sensitivity
		 * again. Queue the slider value at the end of the startup command buffer
		 * so it runs last and wins. */
		sprintf(cmdbuf, "\nsensitivity %f\n", g_SensPending);
		Cbuf_AddText(cmdbuf);
	}
	if (g_ConNotifyHave)
	{
		char notifybuf[64];

		Cvar_SetValue("con_notify", (float)g_ConNotifyPending);
		sprintf(notifybuf, "\ncon_notify %d\n", g_ConNotifyPending);
		Cbuf_AddText(notifybuf);
	}
	Cvar_RegisterVariable(&m_pitch);
	Cvar_RegisterVariable(&m_yaw);
	Cvar_RegisterVariable(&m_side);
	Cvar_RegisterVariable(&lookspring);
	Cvar_RegisterVariable(&lookstrafe);
	return 1;
}

int IN_MouseInit(void) { return 1; }

int IN_Shutdown(void)
{
	IN_DeactivateMouse();
	return 1;
}

BOOL IN_ActivateMouse(void)
{
	if (g_Window)
		SDL_SetRelativeMouseMode(SDL_TRUE);
	g_MouseActive = 1;
	SNDDMA_Resume(); /* user gesture: start Web Audio */
	return TRUE;
}

BOOL IN_DeactivateMouse(void)
{
	if (g_Window)
		SDL_SetRelativeMouseMode(SDL_FALSE);
	g_MouseActive = 0;
	return TRUE;
}

void IN_MouseActivate(void) { IN_ActivateMouse(); }
void IN_MouseDeactivate(void) { IN_DeactivateMouse(); }
int IN_ShowMouse(void) { return 1; }
int IN_HideMouse(void) { return 1; }
void IN_MouseCenter(void) {}
void IN_MouseRestore(void) {}
BOOL IN_Accumulate(void) { return TRUE; }
void IN_ClearStates(void) { g_MouseDx = 0; g_MouseDy = 0; }
int IN_MouseEvent(int buttons) { (void)buttons; return 0; }
BOOL IN_ClearMouseAccum(void) { g_MouseDx = 0; g_MouseDy = 0; return TRUE; }
int IN_ClearMouseState(void) { g_MouseDx = 0; g_MouseDy = 0; return 1; }

void IN_MouseMove(usercmd_t *cmd)
{
	float mx, my;

	/* Auto-grab so look works after a canvas click (pointer lock). */
	if (!g_MouseActive)
		IN_ActivateMouse();

	mx = (float)g_MouseDx * sensitivity.value;
	my = (float)g_MouseDy * sensitivity.value;
	g_MouseDx = 0;
	g_MouseDy = 0;

	if (mx == 0.0f && my == 0.0f)
		return;

	if (in_strafe.state & 1)
		cmd->sidemove += m_side.value * mx;
	else
		cl_viewangles[YAW] -= m_yaw.value * mx;

	/* Always freelook in the browser build (no need to hold +mlook). */
	V_StopPitchDrift();
	if (!(in_strafe.state & 1))
	{
		cl_viewangles[PITCH] += m_pitch.value * my;
		if (cl_viewangles[PITCH] > 80.0f)
			cl_viewangles[PITCH] = 80.0f;
		if (cl_viewangles[PITCH] < -70.0f)
			cl_viewangles[PITCH] = -70.0f;
	}
	else
	{
		cmd->forwardmove -= m_pitch.value * my;
	}
}

void IN_Move(usercmd_t *cmd)
{
	IN_MouseMove(cmd);
}

int IN_StartupJoystick(void) { return 0; }
unsigned int *IN_GetJoyAxisValuePointer(int axis) { (void)axis; return NULL; }
int Joy_AdvancedUpdate_f(void) { return 0; }
void IN_JoyMove(void) {}
int IN_ReadJoystickState(void) { return 0; }
void IN_JoyInput(usercmd_t *cmd) { (void)cmd; }
void Force_CenterView_f(void) { cl_viewangles[PITCH] = 0; }
void Joy_AdvancedUpdate_f_Wrapper(void) {}
