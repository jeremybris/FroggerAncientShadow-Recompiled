@echo off
rem Packs a release: release.bat v1.0.0  ->  FroggerAncientShadow-Recompiled-v1.0.0-Windows-x64.zip beside this file.
rem The zip holds no game files and no game code: the first start (or RecompLauncher's setup step) builds the code
rem from the player's own copy. recomplauncher.json goes at the top of the zip, next to the executable.
setlocal
set "GAME_EXE=Frogger"
set "NAME=FroggerAncientShadow-Recompiled"
cd /d "%~dp0"
if "%~1"=="" (echo Usage: release.bat v1.0.0 & exit /b 1)
set "VERSION=%~1"
rem the build folder: FROGGER_BUILD as tools\build.ps1 has it, else build\ beside port\
if defined FROGGER_BUILD (set "OUT=%FROGGER_BUILD%\b") else (set "OUT=%CD%\..\build\b")
if not exist "%OUT%\%GAME_EXE%.exe" (echo %OUT%\%GAME_EXE%.exe is not built: build first, see README.md & exit /b 1)
if not exist "..\recomplauncher.json" (echo recomplauncher.json is missing beside port\ & exit /b 1)
rem the Visual C++ runtime beside the executable, so a fresh Windows install needs nothing more
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
for /d %%v in ("%VSDIR%\VC\Redist\MSVC\1*") do for /d %%c in ("%%v\x64\Microsoft.VC*.CRT") do set "VCRUNTIME=%%c"
if not exist "%VCRUNTIME%\vcruntime140.dll" (echo Visual C++ runtime not found: install Visual Studio with the C++ workload & exit /b 1)
rem the configure step writes where the SDK is
if not exist "%OUT%\sdk_dir.txt" (echo %OUT%\sdk_dir.txt was not written, configure the build again. & exit /b 1)
set /p SDK=<"%OUT%\sdk_dir.txt"

set "STAGE=%OUT%\release"
set "ZIP=%CD%\%NAME%-%VERSION%-Windows-x64.zip"
rd /s /q "%STAGE%" 2>nul
rem an empty assets folder beside the exe, where the game (files or .iso) goes for players without a launcher
mkdir "%STAGE%\assets" || exit /b 1
echo Put your copy of the game here: its disc image (.iso), or default.xbe with its folders beside it.> "%STAGE%\assets\put the game here.txt"
copy /y "%OUT%\%GAME_EXE%.exe" "%STAGE%\" >nul || exit /b 1
copy /y "%OUT%\dxcompiler.dll" "%STAGE%\" >nul || exit /b 1
copy /y "%OUT%\dxil.dll" "%STAGE%\" >nul || exit /b 1
copy /y "..\recomplauncher.json" "%STAGE%\" >nul || exit /b 1
copy /y "..\README.md" "%STAGE%\" >nul || exit /b 1
copy /y "%SDK%\THIRD_PARTY.txt" "%STAGE%\" >nul || exit /b 1
for %%f in (msvcp140 vcruntime140 vcruntime140_1) do copy /y "%VCRUNTIME%\%%f.dll" "%STAGE%\" >nul || exit /b 1
rem the compiler folder without its work folder: no game code goes in the zip
robocopy "%OUT%\compiler" "%STAGE%\compiler" /e /xd work /njh /njs /nfl /ndl /np >nul
if errorlevel 8 (echo copying the compiler folder failed & exit /b 1)
rem xbe_recomp.exe needs its own copy of the runtime, Windows only looks beside the exe it starts
for %%f in (msvcp140 vcruntime140 vcruntime140_1) do copy /y "%VCRUNTIME%\%%f.dll" "%STAGE%\compiler\" >nul || exit /b 1
rem never the game's code or files, whatever the build folder held
if exist "%STAGE%\%GAME_EXE%.dll" (echo game code in the release folder & exit /b 1)
del /q "%ZIP%" 2>nul
rem Windows' own tar writes the zip with forward slashes, which every unpacker reads
pushd "%STAGE%"
"%SystemRoot%\System32\tar.exe" -a -c -f "%ZIP%" * || (popd & exit /b 1)
popd
echo %ZIP%
