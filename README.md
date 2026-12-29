# Frogger: Ancient Shadow - Recompiled

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

An unofficial PC port of **Frogger: Ancient Shadow** (original Xbox, USA) by static recompilation, built with
[Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp). The game's code is translated to C++ ahead of time
and runs natively on 64-bit Windows and Linux.

**No game files are included.** You need your own copy of the game; the build recompiles it on your machine.

**How to play:** you need the USA Xbox release, as a disc image (`.iso`) or as its extracted files. Put it in the
`assets` folder beside `Frogger.exe` (`Frogger` on Linux), or start the game with
`--game <path to the .iso or folder>`. In
[RecompLauncher](https://recomplauncher.com), pick your copy on the setup screen and press Play.

**Linux:** take the `Linux-x64` archive of a release. It needs a 64-bit x86 Linux with glibc 2.35 or newer
(Ubuntu 22.04, Debian 12, SteamOS 3 and later) and a graphics driver with Vulkan 1.3; the renderer there is
always Vulkan. Its `README.txt` has the details. The Linux build is new: see the status in
[port/README.md](port/README.md) for what has and has not been tried.

What this port adds:

- a recomp settings menu, reached from the game's own Options screen (or F1): display mode, resolution, render
  scale, VSync, FPS cap, texture filtering, audio output, renderer
- true 16:9 widescreen with a wider view, the HUD in the screen's corners and menus kept in proportion
- compiled shaders kept on disk, so only the very first run compiles them
- high frame rates at normal game speed
- HDR10 output with paper white and peak brightness sliders
- options to skip the boot logos and the opening story cutscene
- a Language dropdown that sets the console language the game reads: English and Spanish are in the game, and it
  starts in your PC's language the first time
- Quit game and Default (reset the settings) buttons in the recomp settings menu
- keyboard controls alongside a controller

It is a work in progress: only the start of the game has been tested. See [port/README.md](port/README.md) for
the status, the controls, how to build it and how it works. The scripts used along the way are in `tools/`.

Frogger is a trademark of Konami. This project is not affiliated with or endorsed by Konami.
