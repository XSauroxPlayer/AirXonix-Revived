# AirXonix: porting notes

AirXonix (AxySoft, 2000-2001), a 3D Xonix: fly a helicopter over the field, close off areas free of balls. Italian
edition by Microforum Italia, 2001. The port starts from Black & White Revived's renderer (DirectDraw 7 /
Direct3D 7 on Direct3D 9Ex).

## The version

| File | Facts |
| --- | --- |
| `program.exe` | the game, "Version 1.35g (8-Jan-2001)"; PE time stamp 0x3afe8c82, MD5 887e9f6ff24a94f95b608667da804523, image base 0x400000 |
| `AirXonix.exe` | the launcher: opens `program.exe`, loads `ddraw.dll`, checks that it exports `DirectDrawCreateEx` (DirectX 7), then `WinExec("program.exe")` |
| `music\*.mus` | the music |
| source | the folder of an installed copy; `tools\build.py` leaves out the uninstaller (`unins000.*`), the previous owner's settings (`setup.bin`, `gameinf.bin`), scores (`hscore.bin`) and the start-up log (`initlog.txt`) |

No CD check: the installed folder holds everything. The registration name ("RONDOMEDIA") and its key are in the exe.

## Imports and renderer

`program.exe` imports DDRAW (`DirectDrawCreateEx`, `DirectDrawEnumerateExA`), DSOUND, WINMM (joystick, timers) and
the usual KERNEL32 / USER32 / GDI32. D3DX 7 is linked in statically: `D3DXCreateContextEx` makes the device,
`D3DXCreateTexture` the textures. Everything 3D is drawn as pre-transformed vertices (FVF 0x1c4, XYZRHW + diffuse
+ specular + 1 texture): the game projects by itself.

Render states (FUN_00405770): Gouraud, z-buffer, specular, alpha test off, `ZFUNC` switched between LESSEQUAL and
ALWAYS (FUN_004056e0), additive blending (ONE / ONE) switched on for glows (FUN_00405720), texture stage 0 modulate.

D3DX's `D3DXCreateTexture` calls `IDirectDrawSurface7::SetPrivateData` (vtable +0xa0) on every texture: without it
the game stops with "Creating Texture Surfaces error". The port's renderer keeps a list of private data per surface
(`DDSPD_IUNKNOWNPOINTER` included).

## Files the game writes

All in the game folder (the current folder):

| File | Contents |
| --- | --- |
| `setup.bin` | the start-up options dialog (0x398 bytes from 0x44b048), written hidden: +0x10 selected 3D device, +0x14 device count, from +0x18 per device 6 dwords [id, width, mip-mapping, vsync, high quality, texture resolution] |
| `gameinf.bin` | in-game options and keys |
| `hscore.bin` | high scores |
| `initlog.txt` | start-up and shutdown log |

## Start-up

`DIALOG2`: GIOCA (0x3ef, EndDialog 1), OPZIONI (0x3e8, the `ENG_DIALOG` options: device, resolution, mip-mapping,
VSYNC...), ESCI (0x3ed). The device table is at 0x448ed4 (0xc9 dwords a device).

## Resolutions

FUN_00405da0 lists the device's modes: 16-bit, width 0xf0..0x640 and width == height * 4 / 3, at most 32, sorted by
width with 2000 ("none smaller yet") and 3000 ("taken") as sentinels. The port:

- offers its own modes (`game_modes()`, through `EnumDisplayModes`): 4:3 sizes from 640x480 up to the monitor's
  height, and with `widescreen=1` sizes of the monitor's shape (heights 480..2880 below the monitor's, then the
  monitor's own size);
- patches the filter: widest 0x640 → 0x1000 (0x405ff6), sentinels → 0x10000 / 0x20000 (0x406143, 0x4061e8), the
  4:3 test removed (0x406014, a 6-byte `jnz` → `nop`);
- with no `setup.bin`, the dialog starts every device at the widest offered mode instead of 640 (0x40636d,
  0x406375, 0x4065a7).

Screen size globals: width 0x44ae58, height 0x44af4c.

## Widescreen (Hor+)

The game assumes 4:3. With `S` = the 4:3 width inside the picture (min(W, H * 4 / 3)):

- **Projection** FUN_0040bc90(w, h) sets the focal length (0x535ef0 = w / 2), the centre (0x535f1c / 0x535f20)
  and the clipping ratios (0x535eac, ea8, eb4, eb0). The port jumps to its own: focal S / 2, centre w / 2, h / 2,
  clip ratios from the centre and the focal, so the sides show more.
- **HUD** FUN_00421fb0 lays out lives, timer, level and score (0x5b0230..0x5b0258) with FUN_0040e110 (digits) and
  FUN_0040e290 (quads). The port's version sizes everything from S, keeps the left items from the left edge and
  moves the right items to the right edge.
- **Sprite and text sizes**: FUN_0040dc20 gets W * k; seven references to 0x44ae58 (0x413d34, 0x415ec9, 0x416137,
  0x416991, 0x416b18, 0x416b5b, 0x416b9f) read S instead.
- **The sea around the field**: mesh at 0x57dce8 (8 vertices, stride 0x18: x, y, z, u, v, fade), outer quad x 0..1,
  z 0..1.2, u = 8x, built at 0x41e69c..0x41e778, hole points updated in FUN_0041e7f0. On wide screens its sides
  showed: the port moves them to x -3..4 (u -24..32) and points FUN_0041e7f0's reads of u at constants.
- **The menus' backdrop** (sea and sky quads at 0x53fdf0 / 0x53ff88, built in FUN_00413360, x 0..2, drawn from
  x -1 at 0x41171c / 0x41173c): right side x 2 → 6 (u scaled), drawn from x -3.

Found with the draw trace (`AXR_TRACE_AT`): each draw's screen box and the game's return addresses.

## Timing

FUN_00405bf0 runs once a frame: it waits until at least 6 ms have passed since the last frame (`GetTickCount`),
then keeps the last four frame times (0x43c0b8..0x43c0c4). FUN_00405bb0, the time step every game object uses, is
their mean (at most 100 ms) in whole milliseconds.

- `GetTickCount` moves in 15.6 ms steps on Windows NT, so the game ran at about 64 frames a second. The port hooks
  it with a millisecond count from the performance counter: up to 166 frames a second.
- With vsync on a monitor faster than 166 Hz, frames lasted one or two refreshes in turn. The renderer waits for
  further vertical blanks until 6 ms have passed: every frame lasts two refreshes on 240 Hz (120 frames a second).
- The mean dropped the remainder (8.33 ms frames gave 8: 4% slow, and 4% with 15.6 ms steps too). The port's
  FUN_00405bb0 carries the remainder to the next frame, once a frame (the game asks more than once).

## Full screen and window

The game (through D3DX) asks for a full-screen display mode (`SetDisplayMode`). The renderer keeps the
desktop's mode and covers the monitor with the game's window, the picture scaled with its shape kept. With
`mode=window` the window gets a frame and a client area of the chosen mode's shape, 3/4 of the monitor's height
at most. `ShowWindow(SW_SHOWMAXIMIZED)` becomes a normal show in window mode.

The launcher loads `ddraw.dll` too (the DirectX 7 check): the DLL does nothing in any process but `program.exe`.

## Open

- Small black squares over the sea and the field were seen in one level, not in others: no draw matches them in the
  draw trace. Not known whether the original shows them too.
- Sound, music and joystick are the game's own (DirectSound, WINMM): not changed.
