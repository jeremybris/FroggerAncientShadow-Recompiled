# Start the release build and capture its own window (PrintWindow, so other windows on top do not matter)
# every -Every seconds for -Total seconds into shots\<Prefix>_NN.png (320 wide). -Keys "t:KEY,..." presses KEY at t seconds
# by posting to the game's window only when it is in front is NOT done here: no input is sent by this script.
param([int]$Total = 40, [double]$Every = 2, [string]$Prefix = "boot", [switch]$Keep)
$r = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace N -Name B -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
'@
[void][N.B]::SetProcessDPIAware()
$mine = "$r\port\bin\Frogger.exe"
Get-Process Frogger -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $mine } | Stop-Process -Force
New-Item -ItemType Directory -Force "$r\shots" | Out-Null
Get-ChildItem "$r\shots\${Prefix}_*.png" -ErrorAction SilentlyContinue | ForEach-Object { [IO.File]::Delete($_.FullName) }
$p = Start-Process $mine -WorkingDirectory "$r\port\bin" -PassThru
$sw = [Diagnostics.Stopwatch]::StartNew(); $i = 0
while ($sw.Elapsed.TotalSeconds -lt $Total -and -not $p.HasExited) {
    Start-Sleep -Milliseconds ([int]($Every * 1000)); $p.Refresh(); $h = $p.MainWindowHandle
    $rc = New-Object N.B+RECT; [void][N.B]::GetClientRect($h, [ref]$rc)
    if ($rc.R -le 0) { continue }
    $bmp = New-Object Drawing.Bitmap $rc.R, $rc.B
    $g = [Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc()
    [void][N.B]::PrintWindow($h, $dc, 3); $g.ReleaseHdc($dc); $g.Dispose()
    $small = New-Object Drawing.Bitmap $bmp, 320, 240
    $small.Save(("$r\shots\${Prefix}_{0:D2}.png" -f $i)); $bmp.Dispose(); $small.Dispose()
    "{0:D2}@{1:N0}s" -f $i, $sw.Elapsed.TotalSeconds; $i++
}
if ($p.HasExited) { "EXITED" } elseif (-not $Keep) { [void]$p.CloseMainWindow(); if (-not $p.WaitForExit(6000)) { Stop-Process -Id $p.Id -Force } }
