# Frogger: Ancient Shadow - Recompiled

An unofficial PC port of **Frogger: Ancient Shadow** (original Xbox, USA) by static recompilation, built with
[Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp). The game's code is translated to C++ ahead of time
and runs natively on 64-bit Windows.

**No game files are included.** You need your own copy of the game; the build recompiles it on your machine.

What this port adds:

- a recomp settings menu, reached from the game's own Options screen (or F1): display mode, resolution, render
  scale, VSync, FPS cap, texture filtering, audio output, renderer
- true 16:9 widescreen with a wider view, the HUD and menus kept in proportion
- high frame rates at normal game speed
- HDR10 output with paper white and peak brightness sliders
- options to skip the boot logos and the opening story cutscene
- keyboard controls alongside a controller

It is a work in progress: only the start of the game has been tested. See [port/README.md](port/README.md) for
the status, the controls, how to build it and how it works. The scripts used along the way are in `tools/`.

Frogger is a trademark of Konami. This project is not affiliated with or endorsed by Konami.
