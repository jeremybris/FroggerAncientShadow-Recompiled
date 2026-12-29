# Frogger: Ancient Shadow (Xbox, USA) - static recompilation to PC

Native 64-bit Windows build of the original Xbox game, made with
[Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) (the toolkit behind the BLACK and Athelas ports).
The game's x86 code is translated to C++ ahead of time; the Xbox kernel, Direct3D 8, DirectSound and input
libraries are replaced by the toolkit's Windows implementations (Direct3D 12 / XAudio2 / SDL3).

No game files belong in a repository: `assets/` and `generated/` come from your own disc.

## Status

Unofficial, and a work in progress. Tested from boot through: loading screen, title, main menu, name entry, save
to the hard disk, the opening cutscene, in-game dialogue and hopping around the first village, at 60 and 120
frames a second, in a window, on Direct3D 12.

Not verified: audio by ear (the title music stream opens and no audio errors are logged), a real controller,
anything past the first village, fullscreen mode (borderless, the default, starts and fills the screen), how HDR looks on a display (it starts on all
three renderers), and the Vulkan and Direct3D 11 renderers beyond the title screen.

Linux (new): built with clang and run under Ubuntu 26.04 in WSL2 only, on Mesa's software Vulkan (llvmpipe)
and X11, at 1280x720. There the first-start build of the game's code, the launcher's `--prepare` step with a data
folder, the title menu, a new story, the opening cutscene, in-game dialogue, the first village, the recomp
settings menu and its Default and Quit game buttons all work, and sound reaches the output device. Not tried on
Linux: a real graphics card, Wayland, a controller, HDR, fullscreen on a real screen, a Steam Deck.

## Run

`bin\Frogger.exe` (it finds `assets\` one folder up). Settings are in `bin\settings.toml`; saves go to `bin\hdd\`.

Keyboard (added by this port, `src/common/keyboard.cpp`), merged with a controller on port 1 if one is plugged in:

| Key | Pad |
| --- | --- |
| Arrow keys | D-pad |
| W A S D | Left stick |
| Enter / Backspace | Start / Back |
| Space or Z | A |
| X or Esc | B |
| C / V | X / Y |
| Q / E | Left / right trigger |
| 1 / 2 | White / black |

## RecompLauncher and command-line options

The project follows [RecompLauncher's guide](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md).
`recomplauncher.json` (at the top of the repository, and at the top of every release zip) tells the launcher what
to ask the player for, how to set the game up and start it, where the settings, saves and logs are, and which
settings to show on the game's page. Everything below only applies when these are passed; without them the game
starts and behaves as before.

| | |
| --- | --- |
| `--game <path>` or `--game=<path>` | The player's copy, in place of the `assets` folder: a disc image (`.iso`, a whole disc dump or the game partition) or the folder with `default.xbe`. |
| `--prepare` | Builds the game's code from that copy without a window, printing `progress <0..1> <text>` lines, and exits: 0 when built (`progress 1 Already built` when nothing was to do), 1 with the reason as the last line otherwise. A wrong copy prints `wrong-input game <reason>`. A run that was stopped carries on from the finished files next time. |
| `RECOMPLAUNCHER_DATA` (environment) | One folder for everything the game writes, in place of the folder beside the exe: `settings.toml`, `hdd\` (saves), `logs\`, `CrashDumps\`, `textures\`, the built code in `build\` and its work files in `cache\work\`. |

The game has no updater of its own, so there is nothing to turn off under the launcher.

Known copies listed in `recomplauncher.json` (`dumps`), which the launcher marks as verified:

| Copy | Size in bytes | CRC32 | Where the values come from |
| --- | --- | --- | --- |
| USA, whole disc | 7,825,162,240 | `2f633a83` | [Redump](http://redump.org/disc/55235/) |
| USA, trimmed XISO | 1,162,805,248 | `a2906290` | Not from Redump: a game partition image made from that disc. All 26 files in it were compared, by SHA-1, with the files extracted from the whole disc dump and are identical. A trimmed image made by another tool can differ byte for byte and then plays without the mark. |

On Linux the same options and the same data layout apply; the built code is `build/Frogger.so`.

`release.bat v1.0.0` (in `port\`) packs `FroggerAncientShadow-Recompiled-v1.0.0-Windows-x64.zip` from the build:
the executable, `recomplauncher.json`, the bundled compiler and an empty `assets` folder. It holds no game files
and no game code; the first start, or the launcher's setup step, builds the code from the player's own copy.
`package-linux.sh v1.0.0 [--llvm <LLVM folder>]` does the same on Linux from `bin-linux`:
`FroggerAncientShadow-Recompiled-v1.0.0-Linux-x64.tar.xz`, with clang and lld inside when `--llvm` is given.

## Recomp settings menu

Open the game's own **Options** screen from the title menu and press **X** (the **C** key): the hint
"X RECOMP SETTINGS" sits beside the screen's "Y DEFAULT". **F1** opens the same menu anywhere, also in a level.
Up / Down select, Left / Right change, B (or X key / Esc, Start, F1) saves to `bin\settings.toml` and closes.
While it is open the game gets no input.

| Setting | What it does |
| --- | --- |
| Display mode | Borderless (the default: a borderless window filling the screen at the desktop's resolution), Fullscreen or Windowed. Applied on closing the menu. |
| Resolution | The desktop's, or any mode the monitor lists. Applied on closing the menu. |
| Widescreen | On: a 16:9 picture with a wider view of the world on a 16:9 or wider output. Off: the original 4:3 picture, with bars at the sides. Live. |
| Render scale | Internal resolution, 50% to 200% of the output height. |
| VSync | On or off. |
| FPS cap | 30, 60, the monitor's refresh rate, 120, 144, 240 or unlimited. The game plays at normal speed at any of them (see High frame rates below). Applies at once. |
| HDR | HDR10 output, on any of the three renderers. Needs HDR turned on for the display in Windows; the row's note says whether it is active. Applies at once. |
| HDR paper white | Slider, 80 to 500 nits: how bright the picture's white is. |
| HDR peak brightness | Slider, 400 to 4000 nits: how bright the brightest highlights get. Set it to the display's peak. |
| Texture filtering | The game's own, or 2x to 16x anisotropic. |
| Audio output | Auto, Stereo, Surround or Mono. |
| Language | A dropdown (A opens the list, Left / Right also steps through it) of the ten most spoken languages: English, Chinese, Hindi, Spanish, Arabic, French, Bengali, Portuguese, Russian, Indonesian. It sets the console language the game reads (see Language below). This game has English and Spanish; the others are placeholders, marked "not in this game", and play in English. Next start. |
| Skip logos | Goes from the loading screen straight to the title menu, leaving out the Konami and Dolby logos and the "press START" prompt. Next start. |
| Skip opening cutscene | A new story goes straight to the save prompt and the first conversation, leaving out the opening story cutscene. Off by default. |
| Renderer | Direct3D 12, Direct3D 11 or Vulkan. Next start. |
| Quit game | Closes the game, from anywhere the menu opens (F1 works in-game too). Asks for a second press first; the settings are saved. The title menu's own EXIT only goes back to the "press START" screen, as on the console. |
| Default | Puts every setting in this menu back to how a new install has it. Asks for a second press first; the menu stays open showing the new values. The window follows when the menu closes, the renderer at the next start. Settings that are only in the file (custom textures, texture dumping, `join_ip`) are left alone. |

### Language

An Xbox game asks the console which language it is set to and uses that language when it has it. Here the kernel's
answer (`XC_LANGUAGE`, `runtime/kernel/xboxkrnl.cpp`) comes from the Language setting (`src/common/language.cpp`):
English 1, French 4, Spanish 5, Chinese 8, Portuguese 9; Hindi, Arabic, Bengali, Russian and Indonesian were never
console languages, so the console stays English for them. The game (USA) asks once, in its logo screen
(`0x166329`), and takes Spanish for 5 and English for anything else; with Skip logos on, that screen never runs,
so the skip hook sets the game's language byte (`0x27E06C`) the same way.

`settings.toml` keeps it as `language = 'es'`. A settings file without the key, or with `'auto'`, takes the PC's
language at that start (Windows' display language; `LANGUAGE`, `LC_ALL`, `LC_MESSAGES`, `LANG` on Linux), English
when it is none of the ten, and writes it into the file, so it is only ever picked once: whatever the player
chooses afterwards stays. Default in the menu picks the PC's language again, as a new install would.

### High frame rates

The game needs nothing changed to run above 60 frames a second at normal speed. Each frame it reads the processor's
time stamp counter (`0x1CB20`), turns the time since the last frame into seconds, keeps that between 1/1000 and 1/5
of a second and stores it at `0x333440`, which about 900 places in the game multiply their movement by. So it plays
at the same speed from 5 to 1000 frames a second, and raising the FPS cap gives real extra frames, not repeats.

The same scripted run at 60 and at 120 frames a second (new story, the first conversation, then hopping about the
first area) gave matching pictures at matching times, with the game's own step at 1/60 and 1/120 of a second.

VSync holds the frame rate to the monitor's refresh rate whatever the cap says.

### HDR

The game draws an ordinary 8 bit picture. With HDR on, the runtime makes its swap chain HDR10 (10 bit, BT.2020,
PQ) and a last pass (`kSdrHdr10Hlsl` in the runtime's `gpu/pass_hlsl.h`) puts the picture into it: white at the
paper white setting, and the brighter half of the picture stretched up towards the peak setting, steeply, so
only real highlights get near the peak. With the peak at or under the paper white the picture is shown as in SDR,
only at that white. The recomp menu and its hint are drawn separately at paper white and are not stretched.

With HDR off the output is as before: an SDR swap chain on Direct3D 11 and 12, which Windows shows at its own
SDR brightness (on Vulkan the runtime does that step itself when Windows HDR is on). The settings are `hdr`,
`hdr_paper_white` and `hdr_peak` in `settings.toml`. These are runtime changes, in `runtime-fixes.patch`.

How it is put together:

- The menu is `src/common/recomp_menu.cpp`, drawn with Dear ImGui through the runtime's `ui` hook and driven from
  the `pad` hook, so a controller and the keyboard both work.
- It knows the Options screen is up from a `[[hook]]` on the title scene's call to that screen's per-frame function
  (`0x15D220`). The game's menu text is in its data files, so the entry is a hint on that screen and not a row in
  its list.
- Skip opening cutscene is a `[[hook]]` on the title scene's scene request (`0x15E58E`): a new story asks for scene
  `(2, 1, 8, 0, 0)`, the cutscene, and it is changed to `(2, 1, 0, 0, 6)`, the scene the cutscene itself asks for
  when it ends (`0x1147B0`).
- Widescreen is three hooks in `src/game/hooks.cpp`: `RwCameraSetViewWindow` (`0x1BDB20`) gets a 16:9 view window
  for a 4:3 one, so RenderWare shows and culls for the wider view, and RenderWare's two 2D draw functions
  (`0x1D0050`, `0x1D0080`) have their vertices pulled in around the middle of the screen so the HUD, text and menus
  keep their shape. Vertices on the left or right screen edge stay there, so fades, backdrops and frames still
  fill the screen. Only draws aimed at the screen are touched: the same functions also draw into textures (the
  characters' shadow is one), and those are told apart by the render target's size. The runtime got a `widescreen` setting for it (in `runtime-fixes.patch`).
- The in-game HUD (lives, coins, counters) goes to the corners of the 16:9 picture instead: its sprites are pulled
  in around the side edge they are nearer, so each keeps its size and its distance from that edge. All 2D sprites
  are drawn from one list (`0x21820` walks it and calls `0x20C40` for each); two hooks around that call
  (`SpriteBegin`, `SpriteEnd`) say which sprite a 2D draw belongs to, and the HUD's sprites are the ones with sort
  priority `0x00011xxx` at `+8` that lie wholly in one half of the screen. While a conversation shows the level in
  its framed window the HUD stays inside that window, as the game draws it. With Widescreen off nothing changes.
- With the wider view, a few things the game parks just off a 4:3 screen can be seen at the edges (the Options
  sign's posts on the title screen, for one).

## Build

Needs Visual Studio 2022 Build Tools (C++), LLVM clang, CMake and Ninja, and your own copy of the game.

1. Get the toolkit and apply this port's changes to it (made against its commit `4a07436`):

       git clone https://github.com/TGP482/XboxXBE-Recomp third_party/xr
       git -C third_party/xr apply ../../port/runtime-fixes.patch

2. Put the game in `port\assets`: `python tools\xiso.py extract <iso> port\assets` pulls the files out of a
   disc image.
3. Configure once, then build and start it, from the folder above this one:

       cd port && env.bat cmake --preset release && cd ..
       powershell -ExecutionPolicy Bypass -File tools\iterate.ps1 -Seconds 30 -KeepRunning

That builds, copies the result to `bin\` and starts the game; the first build recompiles the game's code into
`port\generated` and takes a long while. `env.bat <command>` runs any command with the toolchain set up. The
build folders go under `build\` beside `port\`, or under the folder named by the `FROGGER_BUILD` environment
variable: use that if the project sits in a deep folder, because the dependencies' paths get too long.

### Linux

Needs clang, lld, CMake 3.25 or newer, Ninja, git, Python 3 and what SDL builds against. On Ubuntu or Debian:

    sudo apt install clang lld cmake ninja-build git python3 pkg-config libx11-dev libxext-dev libxrandr-dev \
        libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev libwayland-dev wayland-protocols \
        libegl1-mesa-dev libdrm-dev libgbm-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev \
        libudev-dev

Get the toolkit and apply the patch as in step 1 above, then:

    python3 tools/xiso.py extract <iso> port/assets
    port/build.sh
    port/bin-linux/Frogger --game <iso>

`build.sh` configures the `linux-release` preset (build files in `build/linux`, or `$FROGGER_BUILD_DIR`), builds,
and puts `Frogger`, `libdxcompiler.so` and the `compiler` folder into `port/bin-linux`. The first start builds
`Frogger.so`, the game's code, with the system's clang. Windows and input are SDL3, sound is SDL3, the renderer is
Vulkan; the Direct3D renderers and the Windows-only parts of the runtime are left out. The Linux side of the
runtime comes from the same toolkit's Linux port made for
[Jade Empire Recompiled](https://github.com/jeremybris/JadeEmpire-Recompiled), merged into this port's copy.
A release is built on Ubuntu 22.04 so that it runs with glibc 2.35 and newer.

## What had to be done for this game

`config/game.toml` was written by the toolkit's `xbe_symbols` scanner (XDK 5849), then completed by hand. The
lines marked `identified by hand` are:

- `D3D_FvfShader`, the fixed-function shader object the device's current vertex shader pointer starts on. The
  5849 signature set does not find it, the pointer stayed null, and the game's own Direct3D code crashed reading
  it the first time a draw went out with the shader state marked changed (seen about two minutes into a session).
- ten DirectSound functions the 5849 signature set has no bytes for (`DownloadEffectsImage`, `GetEffectData`,
  `CommitEffectData`, `GetOutputLevels`, `StopEx`, `SetOutputBuffer`, `SetAllParameters`, `SetRolloffCurve`,
  `SetPlayRegion`, `SetFormat`);
- `D3DDevice_SetPalette` (RenderWare uses palettized textures; without it they draw as noise);
- `XPP_GamepadType`, the device-type record the game passes to `XInputOpen`;
- one function entry (`0x1FFF10`, a CRT string routine RenderWare installs as a callback).

`runtime-fixes.patch` holds the changes made to the toolkit's runtime: the `widescreen` setting, HDR output
(see above), three things against stutter, and two fixes in `runtime/kernel/files.cpp` needed by RenderWare's asynchronous file reader:

- a file handle opened for asynchronous I/O no longer has its position advanced by reads that give their own
  offset (the game advances it itself, so every other block was being skipped);
- such reads return `STATUS_PENDING` with the result already in the status block and the event set, as a disc
  read does on the console (returning success made RenderWare re-enter a lock it already held).

Against stutter the runtime:

- keeps compiled shaders on disk, in `cache\shaders` in the data folder (`.dxbc` for Direct3D, `.spv` for Vulkan,
  named by a hash of the shader's source and options; `gpu/shader_cache.cpp`). A shader used to be compiled the
  first time each run needed it, a stall of 30 to 400 ms in the middle of play; now that happens once per
  install, and deleting the folder only makes the next run compile them again;
- paces frames on Windows with a high-resolution waitable timer in place of `Sleep(1)`, which oversleeps by up to
  15 ms whenever Windows does not honour the 1 ms timer period;
- writes a `Slow frame:` line to the log for a frame that took far longer than its neighbours, with what happened
  inside it: shaders compiled or read from the cache, pipelines and textures created, files opened, and the game
  thread's own waits (`core/hitch.h`). Attach the log to a report about stutter.

## Tools (in `..\tools`)

- `xiso.py` - list / extract an Xbox disc image
- `xbeinfo.py` - XBE header, sections, library versions, kernel imports
- `xdis.py`, `seclist.py`, `missed.py` - disassembly helpers used to find the functions above
- `sample.py` - samples a running build and shows which guest functions each thread is in
- `iterate.ps1`, `dbgrun.ps1`, `dbgkeys.ps1`, `shot.ps1`, `keys.ps1` - build, run, screenshot and key-press scripts
