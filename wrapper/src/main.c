/* AirXonix Revived: the port's ddraw.dll.

   program.exe imports ddraw.dll, so this DLL is loaded from the game folder before the game's code runs. It
   - patches program.exe in memory for the window and the screen sizes (game.c);
   - is the game's DirectDraw 7 / Direct3D 7, drawn with Direct3D 9 (dd7_*.c, gpu9.c), or with [display]
     renderer=system hands the calls to the system ddraw.dll.
   Nothing is changed on disk but the log. */
#include "port.h"
#include "log.h"
#include <ddraw.h>
#include <stdio.h>
#include <stdlib.h>

char g_game[MAX_PATH];
char g_ini[MAX_PATH];

int ini_int(const char *section, const char *key, int def)
{
    return GetPrivateProfileIntA(section, key, def, g_ini);
}

BOOL hook_iat(HMODULE mod, const char *dll, const char *fn, void *repl, void **orig)
{
    BYTE *base = (BYTE *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return FALSE;
    BOOL done = FALSE;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir.VirtualAddress); d->Name; d++) {
        if (lstrcmpiA((char *)base + d->Name, dll)) continue;
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA *addrs = (IMAGE_THUNK_DATA *)(base + d->FirstThunk);
        for (; names->u1.AddressOfData; names++, addrs++) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            IMAGE_IMPORT_BY_NAME *ibn = (IMAGE_IMPORT_BY_NAME *)(base + names->u1.AddressOfData);
            if (lstrcmpA((char *)ibn->Name, fn)) continue;
            DWORD old;
            VirtualProtect(&addrs->u1.Function, sizeof(void *), PAGE_READWRITE, &old);
            if (orig && !done) *orig = (void *)addrs->u1.Function;
            addrs->u1.Function = (ULONG_PTR)repl;
            VirtualProtect(&addrs->u1.Function, sizeof(void *), old, &old);
            done = TRUE;
        }
    }
    return done;
}

/* ---- the system ddraw.dll ([display] renderer=system, and what our renderer does not do) ---- */

static HMODULE g_sys;

/* Windows' Direct3D 7 (d3dim700.dll, loaded by the system ddraw.dll) imports these from "ddraw.dll", and Windows
   binds them to the ddraw.dll already loaded: this one. They jump to the system ddraw.dll's own. */
#define SYS_FORWARDS(X) X(AcquireDDThreadLock) X(ReleaseDDThreadLock) X(DDInternalLock) X(DDInternalUnlock) \
                        X(D3DParseUnknownCommand) X(CompleteCreateSysmemSurface)
#define DECLARE_FORWARD(name) static FARPROC sys_##name; \
    __declspec(naked) void fwd_##name(void) { __asm { jmp dword ptr [sys_##name] } }
SYS_FORWARDS(DECLARE_FORWARD)
#define RESOLVE_FORWARD(name) sys_##name = GetProcAddress(g_sys, #name);

static FARPROC sys_proc(const char *name)
{
    if (!g_sys) {
        char path[MAX_PATH];
        GetSystemDirectoryA(path, MAX_PATH);
        lstrcatA(path, "\\ddraw.dll");
        g_sys = LoadLibraryA(path);
        if (!g_sys) log_line("cannot load %s", path);
        else { SYS_FORWARDS(RESOLVE_FORWARD) }
    }
    return g_sys ? GetProcAddress(g_sys, name) : NULL;
}

static BOOL own_renderer(void)
{
    char v[16];
    GetPrivateProfileStringA("display", "renderer", "d3d9", v, sizeof v, g_ini);
    return lstrcmpiA(v, "system") != 0;
}

/* ---- exports ---- */

HRESULT WINAPI DirectDrawCreateEx(GUID *guid, void **out, const GUID *iid, IUnknown *outer)
{
    if (own_renderer()) return dd7_DirectDrawCreateEx(guid, out, iid, outer);
    HRESULT (WINAPI *f)(GUID *, void **, const GUID *, IUnknown *) = (void *)sys_proc("DirectDrawCreateEx");
    HRESULT hr = f ? f(guid, out, iid, outer) : E_FAIL;
    log_line("DirectDrawCreateEx (system) = %08lx", hr);
    return hr;
}

/* The game creates DirectDraw only with DirectDrawCreateEx; this one is for other programs that might load us. */
HRESULT WINAPI DirectDrawCreate(GUID *guid, LPDIRECTDRAW *out, IUnknown *outer)
{
    HRESULT (WINAPI *f)(GUID *, LPDIRECTDRAW *, IUnknown *) = (void *)sys_proc("DirectDrawCreate");
    HRESULT hr = f ? f(guid, out, outer) : E_FAIL;
    log_line("DirectDrawCreate (system) = %08lx", hr);
    return hr;
}

HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACKA cb, void *ctx)
{
    if (own_renderer()) {
        cb(NULL, "Primary Display Driver", "display", ctx);
        return DD_OK;
    }
    HRESULT (WINAPI *f)(LPDDENUMCALLBACKA, void *) = (void *)sys_proc("DirectDrawEnumerateA");
    return f ? f(cb, ctx) : E_FAIL;
}

HRESULT WINAPI DirectDrawEnumerateExA(LPDDENUMCALLBACKEXA cb, void *ctx, DWORD flags)
{
    if (own_renderer()) {
        cb(NULL, "Primary Display Driver", "display", ctx, NULL);
        return DD_OK;
    }
    HRESULT (WINAPI *f)(LPDDENUMCALLBACKEXA, void *, DWORD) = (void *)sys_proc("DirectDrawEnumerateExA");
    return f ? f(cb, ctx, flags) : E_FAIL;
}

/* ---- start-up ---- */

static void init(void)
{
    GetModuleFileNameA(NULL, g_game, MAX_PATH);
    char *name = strrchr(g_game, '\\');
    *name++ = 0;
    /* The launcher, AirXonix.exe, loads ddraw.dll only to check that DirectDrawCreateEx exists, then starts
       program.exe: nothing to do (and no log) there. */
    if (lstrcmpiA(name, "program.exe")) return;
    wsprintfA(g_ini, "%s\\AirXonixRevived.ini", g_game);

    g_log_level = ini_int("port", "log", 1);
    char env[16];
    if (GetEnvironmentVariableA("AXR_LOG_LEVEL", env, sizeof env)) g_log_level = atoi(env);
    if (g_log_level > 0) {
        char path[MAX_PATH];
        wsprintfA(path, "%s\\AirXonixRevived.log", g_game);
        log_open(path);
    }
    HMODULE exe = GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((BYTE *)exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    log_line("AirXonix Revived: game %s, exe time stamp %08lx", g_game, nt->FileHeader.TimeDateStamp);

    background_init();
    background_hook(exe);   /* before game.c's hooks of the same functions, which then call these */
    game_init(exe);
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        init();
    } else if (reason == DLL_PROCESS_DETACH) {
        log_line("exit");
        log_close();
    }
    return TRUE;
}
