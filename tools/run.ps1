# Start a build with scripted keys (no focus needed) and capture its window at given times.
# -Keys "9000:DOWN,9600:SPACE"  -Shots "10,14" (seconds after start)  -Prefix name  [-Debug] [-Keep] [-Env "A=1;B=2"]
param([string]$Keys = "", [string]$Shots = "", [string]$Prefix = "run", [switch]$Debug, [switch]$Keep, [int]$Tail = 2, [string]$Env = "", [int]$Width = 640)
$r = Split-Path $PSScriptRoot -Parent
$dir = if ($Debug) { "$r\port\bind" } else { "$r\port\bin" }
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace N -Name R -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
'@
[void][N.R]::SetProcessDPIAware()
Get-Process Frogger -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$r\port\*" } | Stop-Process -Force
$env:FROGGER_KEYS = $Keys
foreach ($kv in $Env.Split(';')) { if ($kv) { $a = $kv.Split('='); Set-Item "env:$($a[0])" $a[1] } }
$p = Start-Process "$dir\Frogger.exe" -WorkingDirectory $dir -PassThru
$sw = [Diagnostics.Stopwatch]::StartNew(); $names = @()
foreach ($t in $Shots.Split(',')) {
    if (-not $t) { continue }
    $ms = [int]([double]$t * 1000 - $sw.ElapsedMilliseconds); if ($ms -gt 0) { Start-Sleep -Milliseconds $ms }
    $p.Refresh(); if ($p.HasExited) { "EXITED"; break }
    $h = $p.MainWindowHandle; $rc = New-Object N.R+RECT; [void][N.R]::GetClientRect($h, [ref]$rc)
    if ($rc.R -le 0) { continue }
    $bmp = New-Object Drawing.Bitmap $rc.R, $rc.B
    $g = [Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc(); [void][N.R]::PrintWindow($h, $dc, 3); $g.ReleaseHdc($dc); $g.Dispose()
    $w = $Width; $hh = [int]($Width * $rc.B / $rc.R)
    $small = New-Object Drawing.Bitmap $bmp, $w, $hh; $n = "${Prefix}_$t"; $small.Save("$r\shots\$n.png"); $bmp.Dispose(); $small.Dispose(); $names += $n
}
Start-Sleep -Seconds $Tail
if (-not $Keep -and -not $p.HasExited) { [void]$p.CloseMainWindow(); if (-not $p.WaitForExit(8000)) { Stop-Process -Id $p.Id -Force } }
if ($Debug) { $log = Get-ChildItem "$dir\logs" | Sort-Object LastWriteTime | Select-Object -Last 1; Copy-Item $log.FullName "$r\debug_last.log" -Force }
"shots: " + ($names -join ',')

