# AirXonix Revived

*[Leggi in italiano](README.it.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

![A level at 3440x1440, 21:9](docs/screenshot.png)

**AirXonix** (AxySoft, 2000-2001), Xonix in 3D: fly a helicopter over the field and close off areas free of balls.
This is the Italian edition (Microforum, version 1.35g), running on Windows 10 and 11 at the resolution of your
monitor, in widescreen too.

The game was made for DirectX 7 (DirectDraw and Direct3D 7). This project gives it a new `ddraw.dll`: DirectDraw
and Direct3D 7 written on top of Direct3D 9, so the game draws at any size with today's graphics cards. The game's
files are unchanged on disk; Windows loads the DLL with them, so you start the game as always.

## Play

1. Download `AirXonix-Revived.zip` from the [Releases](../../releases) page and unzip it.
2. Run `AirXonix\AirXonix.exe`, then GIOCA.

You don't need to install anything, no CD and no administrator rights. The first time, the game starts at your
monitor's resolution; OPZIONI in the start window changes it. Settings and high scores stay in the game folder.

## What it fixes

- **Graphics.** On Windows 10/11 the game stopped at start-up ("Creating Texture Surfaces error"). The new
  `ddraw.dll` implements what the game and its D3DX library use, and draws it with Direct3D 9.
- **Resolution.** The options offered at most 1600x1200; now every size up to your monitor's.
- **Widescreen.** Sizes of your monitor's shape (16:9, 21:9...) are offered too, and the game shows more at the
  sides instead of stretching (Hor+). The lives, timer, level and score keep their size in the corners; the sea
  around the field and the menus' backdrop are widened to fill the screen.
- **Smoothness.** The game timed its frames with a 15.6 ms clock, so it ran at about 64 frames a second. Now it runs
  at up to 166, in step with the monitor (120 on a 240 Hz monitor), and no longer 4% slow from rounding.
- **Full screen.** A borderless window over the monitor, without changing the screen mode; Alt+Tab works.
  It can also run in a window.

## Settings

`AirXonixRevived.ini`, next to the game (open it with Notepad):

| Section | Key | Values (default first) | Effect |
| --- | --- | --- | --- |
| `[display]` | `mode` | `fullscreen`, `window` | fullscreen is a borderless window over the monitor |
| `[display]` | `widescreen` | `1`, `0` | 1 = offer sizes of the monitor's shape and show more at the sides; 0 = only 4:3 sizes, as the original |
| `[display]` | `vsync` | `1`, `0` | wait for the monitor's refresh |
| `[display]` | `stretch` | `0`, `1` | 1 = fill the screen instead of keeping the picture's shape |
| `[display]` | `renderer` | `d3d9`, `system` | the port's renderer, or Windows' own DirectDraw (for comparison; it may not work) |
| `[port]` | `log` | `1`, `0`, `2` | `AirXonixRevived.log`: 0 none, 1 start-up and problems, 2 everything |

The resolution, mip-mapping and texture quality are in the game's own OPZIONI window; sound, music and keys in its
Opzioni menu.

## Building

Needs Python 3 (with `pefile` and `capstone` for `tools\disasm.py` only), 7-Zip and Visual Studio 2022 with C++.
The game is not in this repository: `tools\build.py` takes the folder of an installed AirXonix (its `program.exe`
must be version 1.35g, MD5 `887e9f6ff24a94f95b608667da804523`), by default `AirXonix\` in the project folder.

```
powershell -ExecutionPolicy Bypass -File tools/make_dist.ps1 -Src "path\to\AirXonix"
```

It runs `build.bat` (the DLL) and `tools\build.py` (the game folder, without the uninstaller and the previous
owner's settings), then writes `dist\AirXonix\` and `dist\AirXonix-Revived.zip`. For development,
`python tools\build.py` makes `game\` and `build.bat` puts the DLL in it.

| Path | Contents |
| --- | --- |
| `wrapper\src\` | the `ddraw.dll` sources (C): `dd7_ddraw.c` / `dd7_device.c` DirectDraw and Direct3D 7, `gpu9.c` Direct3D 9, `game.c` the game's patches (resolutions, widescreen, timing, window) |
| `wrapper\AirXonixRevived.ini` | the default settings |
| `tools\` | `build.py`, `make_dist.ps1`, `run_test.ps1` (automated test runs), `disasm.py`, `ghidra\` export script |
| `NOTES.md` | how the game and the port work, and the findings behind each fix |

## Testing

`tools\run_test.ps1` starts the game, sends keys at given seconds, saves the renderer's frames, closes it and prints
what happened. By default a run stays in the background, so the computer remains usable: the game's window is never activated and
stays behind the others, the game is silent and does not move the pointer, dialog boxes are accepted, and keys go
to the window as messages. `-Foreground` runs the game as a player gets it, with real input (don't use the computer
meanwhile); screenshots (`-Shots`) and mouse clicks need it. From the start into a level:

```
powershell -File tools/run_test.ps1 -Seconds 35 -Frames 4 -Keys "6:ENTER 11:ENTER 16:ENTER"
```

Environment variables read by `ddraw.dll`:

| Variable | Effect |
| --- | --- |
| `AXR_TEST_BACKGROUND=1` | the background test mode above (`wrapper\src\background.c`) |
| `AXR_LOG_LEVEL=n` | log level, overrides `[port] log` (2 also logs frames a second) |
| `AXR_FRAMES=s`, `AXR_FRAMES_DIR=folder` | save the picture the game shows every s seconds |
| `AXR_TRACE_AT=ms` | log every draw of the frame at that time: screen box, blending, the game's return addresses |

## License

The code in this repository is under the [MIT License](LICENSE). AirXonix and its data belong to their rights
holders.

## Support

This project is free. If it is useful to you, you can [buy me a coffee on Ko-fi](https://ko-fi.com/xsauroxplayer).
