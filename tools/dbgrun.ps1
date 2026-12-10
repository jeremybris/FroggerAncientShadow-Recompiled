# Build the debug variant, run it for -Seconds, close it normally (flushes the verbose log), print the newest log path.
param([int]$Seconds = 15, [switch]$NoBuild)
$r = Split-Path $PSScriptRoot -Parent
$b = "$(if ($env:FROGGER_BUILD) { $env:FROGGER_BUILD } else { "$r\build" })\bd"
Get-Process Frogger -ErrorAction SilentlyContinue | Stop-Process -Force
if (-not $NoBuild) {
    cmd /c "`"$r\port\env.bat`" cmake --build `"$b`" > `"$r\build_debug.log`" 2>&1"
    if ($LASTEXITCODE -ne 0) { "BUILD FAILED"; Select-String -Path "$r\build_debug.log" -Pattern "error|FAILED" | Select-Object -First 30 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(400, $_.Line.Length)) }; exit 1 }
    Copy-Item "$b\Frogger.exe", "$b\Frogger.dll" "$r\port\bind" -Force
    (Get-Item "$r\port\bind\Frogger.dll").LastWriteTime = Get-Date
}
$p = Start-Process "$r\port\bind\Frogger.exe" -WorkingDirectory "$r\port\bind" -PassThru
$sw = [Diagnostics.Stopwatch]::StartNew()
while ($sw.Elapsed.TotalSeconds -lt $Seconds -and -not $p.HasExited) { Start-Sleep -Milliseconds 500 }
if ($p.HasExited) { "EXITED code=0x{0:X8}" -f $p.ExitCode } else { $p.Refresh(); [void]$p.CloseMainWindow(); if (-not $p.WaitForExit(8000)) { "had to kill"; Stop-Process -Id $p.Id -Force } }
$log = Get-ChildItem "$r\port\bind\logs" | Sort-Object LastWriteTime | Select-Object -Last 1
Copy-Item $log.FullName "$r\debug_last.log" -Force
"log: debug_last.log ($($log.Length) bytes)"
