#pragma once
#include <windows.h>

/* Folders, without a trailing backslash. */
extern char g_game[MAX_PATH];       /* the game folder (where program.exe is) */
extern char g_ini[MAX_PATH];        /* <game>\AirXonixRevived.ini: the port's settings */

/* Replaces mod's import of dll!fn; FALSE if mod does not import it. */
BOOL hook_iat(HMODULE mod, const char *dll, const char *fn, void *repl, void **orig);
int ini_int(const char *section, const char *key, int def);

void game_init(HMODULE exe);        /* game.c: settings, window, patches of program.exe */
HWND game_window(void);

/* background.c: tests in the background (AXR_TEST_BACKGROUND=1) */
extern BOOL g_background;
void background_init(void);
void background_hook(HMODULE mod);
void background_new_window(DWORD *ex);
void background_window(HWND hwnd);

HRESULT WINAPI dd7_DirectDrawCreateEx(GUID *guid, void **out, const GUID *iid, void *outer);   /* dd7_ddraw.c */
