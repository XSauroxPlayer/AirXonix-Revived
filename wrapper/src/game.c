/* AirXonix: the window, the screen sizes the game is offered, and the patches of program.exe.

   Build: program.exe 1.35g / "version 1.37 i" (Rondomedia, Italian), PE time stamp 3afe8c82.

   The game creates one window (class "AirXonix", WS_POPUP, topmost, the size of the screen) and a D3DX full-screen
   context at the size chosen in its options dialog. The port's renderer keeps the desktop's mode: "full screen" is
   that window over the monitor, the picture drawn at the chosen size and scaled to it. [display] mode=window gives
   a framed window instead. */
#include "port.h"
#include "log.h"
#include "gpu9.h"
#include <stdio.h>

#define EXE_STAMP 0x3afe8c82

static HWND g_hwnd;
static BOOL g_windowed;
static BOOL g_wide;       /* [display] widescreen: modes of the monitor's shape, laid out Hor+ */

HWND game_window(void) { return g_hwnd; }

/* ---- the window ---- */

static WNDPROC g_game_proc;

/* The game's window procedure, seen first by the port: tests log the input and focus messages. */
static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYDOWN: case WM_SYSKEYUP: case WM_ACTIVATE: case WM_ACTIVATEAPP:
    case WM_SETFOCUS: case WM_KILLFOCUS:
        log_debug("message %04x %08lx %08lx (foreground %d)", msg, (DWORD)wp, (DWORD)lp, GetForegroundWindow() == hwnd);
        break;
    }
    return CallWindowProcA(g_game_proc, hwnd, msg, wp, lp);
}

/* The framed window of [display] mode=window: a client area of the picture's shape (4:3 until the game sets its
   mode), at most 3/4 of the monitor's work area, centred. */
static void window_rect(int pw, int ph, int *x, int *y, int *w, int *h, DWORD style, DWORD ex)
{
    MONITORINFO mi = { sizeof mi };
    GetMonitorInfoA(MonitorFromPoint((POINT){ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &mi);
    int mw = mi.rcWork.right - mi.rcWork.left, mh = mi.rcWork.bottom - mi.rcWork.top;
    int ch = mh * 3 / 4, cw = ch * pw / ph;
    if (cw > mw * 3 / 4) { cw = mw * 3 / 4; ch = cw * ph / pw; }
    RECT r = { 0, 0, cw, ch };
    AdjustWindowRectEx(&r, style, FALSE, ex);
    *w = r.right - r.left;
    *h = r.bottom - r.top;
    *x = mi.rcWork.left + (mw - *w) / 2;
    *y = mi.rcWork.top + (mh - *h) / 2;
}

static HWND (WINAPI *real_CreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);

static HWND WINAPI my_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD style, int x, int y, int w, int h,
                                      HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    BOOL main = !parent && !g_hwnd && HIWORD(cls) && !lstrcmpA(cls, "AirXonix");
    if (main) background_new_window(&ex);
    if (main && g_windowed) {
        ex &= ~WS_EX_TOPMOST;
        style = WS_OVERLAPPEDWINDOW & ~(WS_MAXIMIZEBOX | WS_THICKFRAME);
        window_rect(4, 3, &x, &y, &w, &h, style, ex);
    }
    HWND hwnd = real_CreateWindowExA(ex, cls, name, style, x, y, w, h, parent, menu, inst, param);
    if (hwnd && main) {
        g_hwnd = hwnd;
        g_game_proc = (WNDPROC)SetWindowLongPtrA(hwnd, GWLP_WNDPROC, (LONG_PTR)window_proc);
        log_line("game window %p: style %08lx ex %08lx %dx%d", hwnd, style, ex, w, h);
        background_window(hwnd);
    }
    return hwnd;
}

/* The game maximizes its window right after creating it (ShowWindow 3): a framed window stays as made. */
static BOOL (WINAPI *real_ShowWindow)(HWND, int);

static BOOL WINAPI my_ShowWindow(HWND hwnd, int cmd)
{
    if (hwnd == g_hwnd && g_windowed && cmd == SW_SHOWMAXIMIZED) cmd = SW_SHOWNORMAL;
    return real_ShowWindow(hwnd, cmd);
}

/* dd7_ddraw.c, when the game takes the full screen with a w x h picture: the window covers the monitor (TRUE),
   or (mode=window) gets the picture's shape. */
BOOL game_place_window(HWND hwnd, DWORD w, DWORD h)
{
    if (hwnd != g_hwnd) return FALSE;   /* D3DX's own windows (its "D3DX Dummy" probes) are left alone */
    if (!g_windowed) return TRUE;
    if (w && h) {
        DWORD style = GetWindowLongA(hwnd, GWL_STYLE), ex = GetWindowLongA(hwnd, GWL_EXSTYLE);
        int x, y, ww, wh;
        window_rect(w, h, &x, &y, &ww, &wh, style, ex);
        SetWindowPos(hwnd, NULL, x, y, ww, wh, SWP_NOZORDER | (g_background ? SWP_NOACTIVATE : 0));
    }
    if (!g_background) SetForegroundWindow(hwnd);
    return FALSE;
}

/* Tests: the device table of the options dialog when a dialog opens. */
static INT_PTR (WINAPI *real_DialogBoxParamA)(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM);

static INT_PTR WINAPI my_DialogBoxParamA(HINSTANCE inst, LPCSTR name, HWND parent, DLGPROC proc, LPARAM lp)
{
    DWORD *dev = (DWORD *)0x448ed4;
    log_debug("dialog %s: %lu devices, selected %lu, saved id %08lx", HIWORD(name) ? name : "#", *(DWORD *)0x448ecc,
              *(DWORD *)0x448ed0, *(DWORD *)0x44b058);
    for (DWORD i = 0; i < *(DWORD *)0x448ecc && i < 8; i++, dev += 0xc9)
        log_debug("  device %lu: d3dx %lu hw %lu id %08lx modes %lu sel %lu", i, dev[0], dev[1], dev[2], dev[0x43], dev[0x44]);
    INT_PTR r = real_DialogBoxParamA(inst, name, parent, proc, lp);
    log_debug("dialog %s = %ld", HIWORD(name) ? name : "#", (long)r);
    return r;
}

/* ---- the screen sizes ---- */

/* The modes the game is offered: 4:3 sizes up to the monitor's height and, with [display] widescreen=1 on a
   monitor wider than 4:3, the monitor's shape at a few heights and its own size. The options dialog keeps only
   16-bit 4:3 modes and saves only the width in setup.bin (see the patches below): of two sizes with the same width
   the wide one is kept. Sorted by width, as the dialog shows them. */
int game_modes(DWORD sizes[][2], int max)
{
    static const DWORD std43[][2] = {
        { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 960 }, { 1400, 1050 }, { 1600, 1200 },
        { 1920, 1440 }, { 2048, 1536 }, { 2560, 1920 }, { 2880, 2160 }, { 3200, 2400 }, { 3840, 2880 },
    };
    static const DWORD wide_h[] = { 480, 600, 720, 768, 900, 1080, 1200, 1440, 1600, 2160, 2880 };
    int mw = GetSystemMetrics(SM_CXSCREEN), mh = GetSystemMetrics(SM_CYSCREEN), n = 0;
    if (g_wide && mw * 3 > mh * 4 + 8) {
        for (int i = 0; i < ARRAYSIZE(wide_h) && (int)wide_h[i] < mh && n < max; i++) {
            sizes[n][0] = (wide_h[i] * mw / mh + 1) & ~1;
            sizes[n][1] = wide_h[i];
            n++;
        }
        if (n < max) { sizes[n][0] = mw; sizes[n][1] = mh; n++; }
    }
    int wide = n;
    for (int i = 0; i < ARRAYSIZE(std43) && n < max; i++) {
        if (i > 2 && (int)std43[i][1] > mh) break;
        BOOL taken = FALSE;
        for (int j = 0; j < wide; j++) taken |= sizes[j][0] == std43[i][0];
        if (taken) continue;
        sizes[n][0] = std43[i][0];
        sizes[n][1] = std43[i][1];
        n++;
    }
    for (int i = 1; i < n; i++)   /* by width */
        for (int j = i; j > 0 && sizes[j][0] < sizes[j - 1][0]; j--) {
            DWORD t0 = sizes[j][0], t1 = sizes[j][1];
            sizes[j][0] = sizes[j - 1][0]; sizes[j][1] = sizes[j - 1][1];
            sizes[j - 1][0] = t0; sizes[j - 1][1] = t1;
        }
    return n;
}

/* ---- widescreen ---- */

/* The game lays everything out from the mode's width (DAT_0044ae58) and height (DAT_0044af4c), as if the screen
   were 4:3: the 3D focal length is half the width, the HUD and the sprites are sized by width / 640. On a wider
   mode that crops the picture at the top and bottom and stretches the HUD. The port lays it out from the width
   the screen would have at 4:3 (g_w43 = height * 4 / 3, at most the width) and lets the 3D view show more at the
   sides (Hor+); the HUD keeps its size, its right-hand items move to the right edge. On a 4:3 mode nothing changes. */

#define GAME_W (*(int *)0x44ae58)
#define GAME_H (*(int *)0x44af4c)
static int g_w43 = 640;   /* the game reads it where it read the width for sprite sizes (patched addresses) */

static void update_w43(void)
{
    int w = GAME_W, h = GAME_H, w43 = h * 4 / 3;
    g_w43 = w43 && w43 < w ? w43 : w;
}

static float f32(DWORD bits) { union { DWORD d; float f; } u = { bits }; return u.f; }
#define F32(addr) (*(float *)(addr))

/* Replaces FUN_0040bc90(width, height), the projection: screen x = X * focal / Z + centre (FUN_0040bea0,
   FUN_0040cd30, FUN_0040dc70), clipped at |X / Z| < (centre x - 1) / focal and |Y / Z| < (centre y - 1) / focal.
   The original's focal length is width / 2. */
static void __cdecl projection(int w, int h)
{
    update_w43();
    float focal = (float)(g_w43 >> 1), cx = (float)(w >> 1), cy = (float)(h >> 1);
    F32(0x535ef0) = focal;
    F32(0x535f1c) = cx;
    F32(0x535f20) = cy;
    F32(0x535eac) = (cx - 1) / focal;
    F32(0x535ea8) = -F32(0x535eac);
    F32(0x535eb4) = (cy - 1) / focal;
    F32(0x535eb0) = -F32(0x535eb4);
    log_line("projection: %dx%d, focal %.0f (4:3 width %d)", w, h, focal, g_w43);
}

typedef void (__cdecl *DigitsFn)(float u0, float u1, float du, float dv, float w, float h);
typedef void (__cdecl *QuadFn)(float x, float y, float w, float h, float u, float v, float du, float dv);
#define HUD_DIGITS ((DigitsFn)0x40e110)
#define HUD_QUAD ((QuadFn)0x40e290)
#define HUD_INT(addr) (*(int *)(addr))

/* Replaces FUN_00421fb0, the HUD layout: lives (heart, top left), time (clock, top right), level and % (bottom
   left), score (bottom right). Same numbers as the original with sizes and left positions from g_w43 and the
   right-hand positions measured from the right edge. */
static void __cdecl hud_layout(void)
{
    update_w43();
    int W = GAME_W, H = GAME_H, S = g_w43;
#define X(k) (S * (k) / 640)                   /* size, or position from the left */
#define R(k) (W - S * (640 - (k)) / 640)       /* position from the right */
    BOOL big = W > 0x1df;
    int icon = big ? X(32) : X(0x30), lh = big ? H * 0x14 / 480 : H * 0x1f / 480, ly = H - lh;
    HUD_INT(0x5b0234) = big ? H * 4 / 480 : H * 6 / 480;
    HUD_INT(0x5b0238) = big ? R(0x230) : R(0x208);
    HUD_INT(0x5b023c) = big ? R(0x240) : R(0x220);
    HUD_INT(0x5b0244) = big ? R(0x220) : R(0x1f0);
    HUD_INT(0x5b024c) = big ? X(64) : X(0x60);
    HUD_INT(0x5b0254) = big ? X(0x79) : X(0xae);
    HUD_INT(0x5b0248) = big ? H * 0x1cc / 480 : H * 0x1c2 / 480;
    HUD_INT(0x5b0230) = icon;
    HUD_INT(0x5b0240) = HUD_INT(0x5b0234);
    HUD_INT(0x5b0250) = HUD_INT(0x5b0248);
    HUD_INT(0x5b0258) = HUD_INT(0x5b0248);
    HUD_DIGITS(f32(0x3ea00000), f32(0x3f700000), f32(0x3b800000), f32(0x3da80000), (float)S * (big ? 0.025f : 0.0375f),
               (float)H * (big ? 0.041666668f : 0.0625f));
    float fi = (float)icon;
    HUD_QUAD(0, 0, fi, fi, f32(0x3e810000), f32(0x3e020000), f32(0x3df80000), f32(0x3df80000));
    HUD_QUAD((float)(W - icon), 0, fi, fi, f32(0x3ec10000), f32(0x3e020000), f32(0x3df80000), f32(0x3df80000));
    HUD_QUAD(0, (float)ly, (float)(big ? X(64) : X(0x60)), (float)lh, f32(0x3f010000), f32(0x3e080000), f32(0x3e780000),
             f32(0x3da00000));
    HUD_QUAD((float)(big ? X(0x60) : X(0x90)), (float)ly, (float)(big ? X(0x1a) : X(0x1e)), (float)lh, f32(0x3f588000),
             f32(0x3e040000), f32(0x3db80000), f32(0x3db00000));
#undef X
#undef R
}

/* Instructions that read the width to size sprites and 3D texts (FUN_0040dc20's pixel size, scaled by 1 / Z in
   FUN_0040dc70): their address operand becomes &g_w43. */
static const DWORD g_sprite_size_refs[] = { 0x413d34, 0x415ec9, 0x416137, 0x416991, 0x416b18, 0x416b5b, 0x416b9f };

static void write_code(DWORD addr, const void *bytes, int len)
{
    DWORD old;
    VirtualProtect((void *)(ULONG_PTR)addr, len, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)(ULONG_PTR)addr, bytes, len);
    VirtualProtect((void *)(ULONG_PTR)addr, len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)addr, len);
}

static void jump_to(DWORD addr, const BYTE *expect, int n, void *target, const char *what)
{
    if (memcmp((void *)(ULONG_PTR)addr, expect, n)) {
        log_line("patch at %08lx (%s): unexpected bytes, skipped", addr, what);
        return;
    }
    BYTE jmp[5] = { 0xe9 };
    *(DWORD *)(jmp + 1) = (DWORD)(ULONG_PTR)target - (addr + 5);
    write_code(addr, jmp, 5);
}

/* The sea under the playing field (FUN_0041e5xx builds it, drawn at 0x41eac1): a quad x 0..1, z 0..1.2 with u = 8x,
   v = 8z, fading out towards z = 1.2, and a hole where the field's reflection goes. At 4:3 its sides stay off
   screen; Hor+ shows them. The port makes it wider (x -3..4, u still 8x). FUN_0041e7f0 places the
   hole's points by x * (u3 - u0) + u0, assuming the quad spans x 0..1: it now reads 8 and 0 from the port. */
static const float g_sea_u0 = 0.0f, g_sea_u3 = 8.0f;

static void wider_sea(void)
{
    static const struct { DWORD at; DWORD old, new; } imm[] = {
        { 0x41e69c + 6, 0, 0xc0400000 },            /* v0 x: 0 -> -3 */
        { 0x41e6d8 + 6, 0, 0xc0400000 },            /* v1 x */
        { 0x41e714 + 6, 0x3f800000, 0x40800000 },   /* v2 x: 1 -> 4 */
        { 0x41e750 + 6, 0x3f800000, 0x40800000 },   /* v3 x */
        { 0x41e6c4 + 6, 0, 0xc1c00000 },            /* v0 u: 0 -> -24 */
        { 0x41e700 + 6, 0, 0xc1c00000 },            /* v1 u */
        { 0x41e73c + 6, 0x41000000, 0x42000000 },   /* v2 u: 8 -> 32 */
        { 0x41e778 + 6, 0x41000000, 0x42000000 },   /* v3 u */
    };
    static const struct { DWORD at; DWORD old; const float *new; } ref[] = {
        { 0x41e812 + 2, 0x57dd40, &g_sea_u3 }, { 0x41e818 + 2, 0x57dcf8, &g_sea_u0 },
        { 0x41e864 + 2, 0x57dcf8, &g_sea_u0 }, { 0x41e892 + 2, 0x57dcf8, &g_sea_u0 },
    };
    for (int i = 0; i < ARRAYSIZE(imm); i++)
        if (*(DWORD *)(ULONG_PTR)imm[i].at != imm[i].old || *(DWORD *)(ULONG_PTR)(imm[i].at - 4) < 0x57dcec) {
            log_line("patch at %08lx (wider sea): unexpected bytes, skipped", imm[i].at);
            return;
        }
    for (int i = 0; i < ARRAYSIZE(ref); i++)
        if (*(DWORD *)(ULONG_PTR)ref[i].at != ref[i].old) {
            log_line("patch at %08lx (wider sea): unexpected bytes, skipped", ref[i].at);
            return;
        }
    for (int i = 0; i < ARRAYSIZE(imm); i++) write_code(imm[i].at, &imm[i].new, 4);
    for (int i = 0; i < ARRAYSIZE(ref); i++) {
        DWORD to = (DWORD)(ULONG_PTR)ref[i].new;
        write_code(ref[i].at, &to, 4);
    }
}

/* The menus' backdrop (FUN_00413360 builds it, drawn at 0x41171c / 0x41173c with x offset -1): a sea quad and a
   sky quad, x 0..2 (u = 8x and 2x). Hor+ shows black beyond their sides. The port moves their right side to x 6
   (u 48 and 12) and draws them from x -3. The left side is stored from a register (no room for a constant). */
static void wider_menu_backdrop(void)
{
    static const struct { DWORD at; DWORD old, new; } imm[] = {
        { 0x4133d3 + 6, 0x40000000, 0x40c00000 }, { 0x413405 + 6, 0x40000000, 0x40c00000 },   /* sea x: 2 -> 6 */
        { 0x4133f1 + 6, 0x41800000, 0x42400000 }, { 0x413423 + 6, 0x41800000, 0x42400000 },   /* sea u: 16 -> 48 */
        { 0x4134b2 + 6, 0x40000000, 0x40c00000 }, { 0x4134e9 + 6, 0x40000000, 0x40c00000 },   /* sky x: 2 -> 6 */
        { 0x4134d5 + 6, 0x40800000, 0x41400000 }, { 0x413507 + 6, 0x40800000, 0x41400000 },   /* sky u: 4 -> 12 */
        { 0x41171c + 11, 0xbf800000, 0xc0400000 }, { 0x41173c + 11, 0xbf800000, 0xc0400000 }, /* drawn at x -1 -> -3 */
    };
    for (int i = 0; i < ARRAYSIZE(imm); i++)
        if (*(DWORD *)(ULONG_PTR)imm[i].at != imm[i].old) {
            log_line("patch at %08lx (wider menu backdrop): unexpected bytes, skipped", imm[i].at);
            return;
        }
    for (int i = 0; i < ARRAYSIZE(imm); i++) write_code(imm[i].at, &imm[i].new, 4);
}

static void widescreen(void)
{
    if (g_wide) {
        wider_sea();
        wider_menu_backdrop();
    }
    for (int i = 0; i < ARRAYSIZE(g_sprite_size_refs); i++) {
        DWORD addr = g_sprite_size_refs[i], to = (DWORD)(ULONG_PTR)&g_w43;
        if (*(DWORD *)(ULONG_PTR)addr != 0x44ae58) log_line("patch at %08lx (sprite size): unexpected bytes, skipped", addr);
        else write_code(addr, &to, 4);
    }
    static const BYTE proj[] = { 0x55, 0x8b, 0xec, 0x83, 0xec, 0x08 };          /* push ebp; mov ebp, esp; sub esp, 8 */
    static const BYTE hud[] = { 0x8b, 0x0d, 0x58, 0xae, 0x44, 0x00 };          /* mov ecx, [0x44ae58] */
    jump_to(0x40bc90, proj, sizeof proj, projection, "projection");
    jump_to(0x421fb0, hud, sizeof hud, hud_layout, "HUD layout");
}

/* ---- patches ---- */

typedef struct { DWORD addr; BYTE old[8], new[8]; int len; const char *what; } Patch;

static const Patch g_patches[] = {
    /* FUN_00405da0, the modes of the options dialog: width 0xf0..0x640 → 0xf0..0x1000 */
    { 0x405ff6, { 0x40, 0x06, 0x00, 0x00 }, { 0x00, 0x10, 0x00, 0x00 }, 4, "widest mode 1600 -> 4096" },
    /* the same function sorts them by width with 2000 as "none smaller yet" and 3000 as "taken" */
    { 0x406143, { 0xd0, 0x07, 0x00, 0x00 }, { 0x00, 0x00, 0x01, 0x00 }, 4, "mode sort: 2000 -> 65536" },
    { 0x4061e8, { 0xb8, 0x0b, 0x00, 0x00 }, { 0x00, 0x00, 0x02, 0x00 }, 4, "mode sort: 3000 -> 131072" },
    /* ... and only width == height * 4 / 3 (jne at 0x406014): any shape */
    { 0x406014, { 0x0f, 0x85, 0x90, 0x00, 0x00, 0x00 }, { 0x66, 0x0f, 0x1f, 0x44, 0x00, 0x00 }, 6, "modes of any shape" },
};

static void apply_patches(void)
{
    for (int i = 0; i < ARRAYSIZE(g_patches); i++) {
        const Patch *p = &g_patches[i];
        BYTE *at = (BYTE *)(ULONG_PTR)p->addr;
        if (memcmp(at, p->old, p->len)) {
            log_line("patch at %08lx (%s): unexpected bytes, skipped", p->addr, p->what);
            continue;
        }
        DWORD old;
        VirtualProtect(at, p->len, PAGE_EXECUTE_READWRITE, &old);
        memcpy(at, p->new, p->len);
        VirtualProtect(at, p->len, old, &old);
        FlushInstructionCache(GetCurrentProcess(), at, p->len);
        log_debug("patched %08lx: %s", p->addr, p->what);
    }
}

/* With no setup.bin, the options dialog starts every 3D driver at 640x480 (0x280 at 0x40636b / 0x406373 in
   FUN_004062c0, 0x4065a5 in FUN_00406480): the port makes that the largest mode it offers. */
static void default_width(void)
{
    static const DWORD at[] = { 0x40636d, 0x406375, 0x4065a7 };
    DWORD sizes[32][2];
    int n = game_modes(sizes, 32);
    DWORD w = sizes[n - 1][0];   /* the widest */
    for (int i = 0; i < ARRAYSIZE(at); i++) {
        DWORD *p = (DWORD *)(ULONG_PTR)at[i], old;
        if (*p != 0x280) {
            log_line("patch at %08lx (default width): unexpected bytes, skipped", at[i]);
            continue;
        }
        VirtualProtect(p, 4, PAGE_EXECUTE_READWRITE, &old);
        *p = w;
        VirtualProtect(p, 4, old, &old);
    }
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);
    log_debug("default width %lu", w);
}

/* The game paces itself on GetTickCount (FUN_00405bf0: at least 6 ms a frame, the mean of the last four frame times
   is the game's time step). GetTickCount moves in 15.6 ms steps on Windows NT: about 64 frames a second, uneven on
   a 120-240 Hz monitor. The port gives it a millisecond count from the performance counter instead. */
static DWORD WINAPI my_GetTickCount(void)
{
    static LARGE_INTEGER freq, start;
    static DWORD base;
    LARGE_INTEGER now;
    if (!freq.QuadPart) {
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&start);
        base = GetTickCount();
    }
    QueryPerformanceCounter(&now);
    return base + (DWORD)((now.QuadPart - start.QuadPart) * 1000 / freq.QuadPart);
}

/* FUN_00405bb0, the game's time step: the mean of the last four frame times (0x43c0b8..0x43c0c4, set once a frame
   by FUN_00405bf0 at the time in 0x44b428), at most 100 ms. The original drops the remainder of the division
   (8.33 ms frames give 8: the game runs 4% slow); the port carries it to the next frame. */
static DWORD step(void)
{
    static DWORD frame, carry, last;
    DWORD now = *(DWORD *)0x44b428;
    if (now != frame) {   /* a new frame: callers may ask more than once */
        const DWORD *t = (const DWORD *)0x43c0b8;
        DWORD sum = t[0] + t[1] + t[2] + t[3] + carry;
        frame = now;
        last = sum >> 2;
        carry = sum & 3;
    }
    return last > 100 ? 100 : last;
}

void game_init(HMODULE exe)
{
    char mode[32];
    GetPrivateProfileStringA("display", "mode", "fullscreen", mode, sizeof mode, g_ini);
    g_windowed = !lstrcmpiA(mode, "window") || g_background;
    g_wide = ini_int("display", "widescreen", 1) != 0;
    log_line("display: %s%s", g_windowed ? "window" : "full screen", g_wide ? ", widescreen" : "");

    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((BYTE *)exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == EXE_STAMP) {
        apply_patches();
        default_width();
        static const BYTE step_bytes[] = { 0x55, 0x8b, 0xec, 0x51, 0x53, 0xa1, 0xb8, 0xc0, 0x43, 0x00 };
        jump_to(0x405bb0, step_bytes, sizeof step_bytes, step, "time step");
        widescreen();   /* also with widescreen=0: on a 4:3 mode it lays out as the original */
    }
    else log_line("program.exe is not the known build (time stamp %08lx): no patches", nt->FileHeader.TimeDateStamp);

    hook_iat(exe, "USER32.dll", "CreateWindowExA", my_CreateWindowExA, (void **)&real_CreateWindowExA);
    hook_iat(exe, "USER32.dll", "ShowWindow", my_ShowWindow, (void **)&real_ShowWindow);
    hook_iat(exe, "KERNEL32.dll", "GetTickCount", my_GetTickCount, NULL);
    gpu_min_frame(6000);
    hook_iat(exe, "USER32.dll", "DialogBoxParamA", my_DialogBoxParamA, (void **)&real_DialogBoxParamA);
}
