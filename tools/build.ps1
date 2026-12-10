# Build and deploy without running: -Debug builds the debug tree into port\bind, otherwise release into port\bin.
param([switch]$Debug)
$r = Split-Path $PSScriptRoot -Parent
$s = $(if ($env:FROGGER_BUILD) { $env:FROGGER_BUILD } else { "$r\build" })  # build folders: FROGGER_BUILD, else build\ here
if ($Debug) { $b = "$s\bd"; $out = "$r\port\bind"; $log = "$r\build_debug.log" } else { $b = "$s\b"; $out = "$r\port\bin"; $log = "$r\build.log" }
Get-Process Frogger -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$r\port\*" } | Stop-Process -Force
cmd /c "`"$r\port\env.bat`" cmake --build `"$b`" > `"$log`" 2>&1"
if ($LASTEXITCODE -ne 0) { "BUILD FAILED"; Select-String -Path $log -Pattern "error|FAILED" | Select-Object -First 30 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(400, $_.Line.Length)) }; exit 1 }
Copy-Item "$b\Frogger.exe", "$b\Frogger.dll" $out -Force
(Get-Item "$out\Frogger.dll").LastWriteTime = Get-Date
"BUILD OK"
