# Debug build: start, wait -Boot seconds, send -Keys, close normally, copy the log to debug_last.log.
param([int]$Boot = 22, [string]$Keys = "ENTER,wait:4000,F3,wait:1000", [switch]$Build)
$r = Split-Path $PSScriptRoot -Parent
$b = "$(if ($env:FROGGER_BUILD) { $env:FROGGER_BUILD } else { "$r\build" })\bd"
Get-Process Frogger -ErrorAction SilentlyContinue | Stop-Process -Force
if ($Build) {
    cmd /c "`"$r\port\env.bat`" cmake --build `"$b`" > `"$r\build_debug.log`" 2>&1"
    if ($LASTEXITCODE -ne 0) { "BUILD FAILED"; Select-String -Path "$r\build_debug.log" -Pattern "error|FAILED" | Select-Object -First 30 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(400, $_.Line.Length)) }; exit 1 }
    Copy-Item "$b\Frogger.exe", "$b\Frogger.dll" "$r\port\bind" -Force
    (Get-Item "$r\port\bind\Frogger.dll").LastWriteTime = Get-Date
}
$p = Start-Process "$r\port\bind\Frogger.exe" -WorkingDirectory "$r\port\bind" -PassThru
Start-Sleep -Seconds $Boot
& "$PSScriptRoot\keys.ps1" -Keys $Keys
$p.Refresh(); [void]$p.CloseMainWindow(); if (-not $p.WaitForExit(8000)) { "had to kill"; Stop-Process -Id $p.Id -Force }
$log = Get-ChildItem "$r\port\bind\logs" | Sort-Object LastWriteTime | Select-Object -Last 1
Copy-Item $log.FullName "$r\debug_last.log" -Force
"log: debug_last.log ($($log.Length) bytes)"
