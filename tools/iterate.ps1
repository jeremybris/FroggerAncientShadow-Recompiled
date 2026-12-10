# Rebuild the port, copy it beside the assets, run it for -Seconds, then report state and the log tail.
param([int]$Seconds = 30, [switch]$NoBuild, [switch]$KeepRunning)
$r = Split-Path $PSScriptRoot -Parent
$b = "$(if ($env:FROGGER_BUILD) { $env:FROGGER_BUILD } else { "$r\build" })\b"
New-Item -ItemType Directory -Force "$r\port\bin" | Out-Null
Get-Process Frogger -ErrorAction SilentlyContinue | Stop-Process -Force
if (-not $NoBuild) {
    cmd /c "`"$r\port\env.bat`" cmake --build `"$b`" > `"$r\build.log`" 2>&1"
    if ($LASTEXITCODE -ne 0) { "BUILD FAILED"; Select-String -Path "$r\build.log" -Pattern "error|FAILED" | Select-Object -First 30 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(400, $_.Line.Length)) }; exit 1 }
    Copy-Item "$b\Frogger.exe", "$b\Frogger.dll", "$b\dxcompiler.dll", "$b\dxil.dll" "$r\port\bin" -Force
    # the runtime treats a DLL older than the exe as stale; a relink of the exe alone leaves the DLL valid
    (Get-Item "$r\port\bin\Frogger.dll").LastWriteTime = Get-Date
}
Remove-Item "$r\port\bin\logs\*" -Force -ErrorAction SilentlyContinue
$p = Start-Process "$r\port\bin\Frogger.exe" -WorkingDirectory "$r\port\bin" -PassThru
$sw = [Diagnostics.Stopwatch]::StartNew()
while ($sw.Elapsed.TotalSeconds -lt $Seconds -and -not $p.HasExited) { Start-Sleep -Milliseconds 500 }
$p.Refresh()
if ($p.HasExited) { "EXITED after $([int]$sw.Elapsed.TotalSeconds)s code=0x{0:X8}" -f $p.ExitCode }
else {
    "RUNNING after ${Seconds}s cpu=$([int]$p.TotalProcessorTime.TotalSeconds)s ws=$([int]($p.WorkingSet64/1MB))MB responding=$($p.Responding) title='$($p.MainWindowTitle)'"
    if (-not $KeepRunning) { Stop-Process -Id $p.Id -Force }
}
Get-ChildItem "$r\port\bin\logs" | ForEach-Object { Get-Content $_.FullName | Select-Object -Skip 22 | Select-Object -First 70 | ForEach-Object { $_.Substring(0, [Math]::Min(220, $_.Length)) } }
