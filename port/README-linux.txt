FROGGER: ANCIENT SHADOW - RECOMPILED, LINUX BUILD
An unofficial native Linux port of the original Xbox version of Frogger: Ancient Shadow (USA).
https://github.com/jeremybris/FroggerAncientShadow-Recompiled

This download contains NO game code and NO game data. You need your own copy of the game: the USA
Xbox release, as a disc image (.iso, a whole disc dump or a trimmed one) or as its extracted files.
Frogger is a trademark of Konami. Not affiliated with or endorsed by Konami.


HOW TO START

1. Extract the whole archive into a folder you can write to:
     tar -xf FroggerAncientShadow-Recompiled-*-Linux-x64.tar.xz
2. Copy your disc image (.iso) into the "assets" folder (or the game's files, with default.xbe).
3. Start Frogger (from a terminal: ./Frogger).

The FIRST start translates the game's code from your copy for your PC. A progress window shows
while it works; it takes a minute or so and happens only once.

To use a disc image where it is, without copying it:  ./Frogger --game "/path/to/Frogger.iso"


REQUIREMENTS

A 64-bit x86 Linux with glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36, SteamOS 3 and
later). A graphics card and driver with Vulkan 1.3. X11 or Wayland.

If the archive has no "compiler/llvm" folder, the first start needs Clang and LLD from your system:
  Ubuntu / Debian:  sudo apt install clang lld
  Fedora:           sudo dnf install clang lld
  Arch:             sudo pacman -S clang lld


CONTROLS

A controller works as on the console. The keyboard always works too:

  Arrow keys ......... D-pad               W A S D ........... left stick
  Enter / Backspace .. START / BACK        Space or Z ........ A
  X or Esc ........... B                   C, V .............. X, Y
  Q, E ............... left, right trigger 1, 2 .............. White, Black


RECOMP SETTINGS

Press X on the game's own Options screen, or F1 at any time: display mode, resolution, widescreen,
render scale, VSync, FPS cap, HDR with paper white and peak brightness, texture filtering, audio
output, language, skip logos, skip the opening cutscene, "Quit game", and "Default", which puts
every setting of the menu back to what a new install has. The renderer is always Vulkan on Linux.

Language is a list of the ten most spoken languages and sets the console language the game reads.
This game has English and Spanish; the others play in English. The first start takes your system's
language (LANG and friends); after that it only changes when you change it.


WHERE THINGS ARE

  hdd/ ................... the console's hard disk: your save games
  settings.toml .......... your settings
  logs/frogger.log ....... the log of the last run
  cache/shaders/ ......... compiled shaders, kept so a later run does not stutter
                           compiling them again; safe to delete
  Frogger.so ............. the game's code, translated on your PC at the first start

Keep Frogger, libdxcompiler.so and the compiler and assets folders together.
Saves are the same files as the Windows build's: copy "hdd" across to carry on.

Under RecompLauncher (recomplauncher.com) all of the above are in the "recompdata" folder instead.
The launcher asks for your copy of the game, so nothing goes in "assets".


KNOWN ISSUES

This is a work in progress, and the Linux build is new.
It has only been run in a virtual machine with software graphics (Ubuntu 26.04 under WSL2, Mesa
llvmpipe, X11): the first-start build, the title menu, a new story, the opening cutscene, dialogue,
the first village and the recomp settings menu work there. Not tried yet: a real graphics card,
Wayland, a controller, HDR, a Steam Deck. Reports are welcome.

To report a problem, describe where you were and attach logs/frogger.log:
https://github.com/jeremybris/FroggerAncientShadow-Recompiled/issues


CREDITS AND LICENCES

Built on Xbox XBE Recomp by TGP482 (MIT, compiler/LICENSE): https://github.com/TGP482/XboxXBE-Recomp
The libraries built into the program are listed in THIRD_PARTY.txt. When the compiler folder holds
Clang and LLD, they are from the LLVM project (compiler/llvm/LLVM-LICENSE.txt). libdxcompiler.so is
Microsoft's DirectX Shader Compiler. Frogger: Ancient Shadow belongs to its owners.
