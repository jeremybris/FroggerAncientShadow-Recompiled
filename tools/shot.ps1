# Capture the running game's window area from the screen into shots\<Name>.png (640 wide).
param([string]$Name = "shot")
$r = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace N -Name W -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
[StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
'@
[void][N.W]::SetProcessDPIAware()
$p = Get-Process Frogger -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $p) { "game not running"; exit 1 }
$h = $p.MainWindowHandle
[void][N.W]::SetForegroundWindow($h); Start-Sleep -Milliseconds 400
$rc = New-Object N.W+RECT; [void][N.W]::GetClientRect($h, [ref]$rc)
$pt = New-Object N.W+POINT; [void][N.W]::ClientToScreen($h, [ref]$pt)
if ($rc.R -le 0) { "no client area"; exit 1 }
$bmp = New-Object Drawing.Bitmap $rc.R, $rc.B
$g = [Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size); $g.Dispose()
$small = New-Object Drawing.Bitmap $bmp, 640, ([int](640 * $rc.B / $rc.R))
New-Item -ItemType Directory -Force "$r\shots" | Out-Null
$small.Save("$r\shots\$Name.png"); $bmp.Dispose(); $small.Dispose()
"saved shots\$Name.png ($($rc.R)x$($rc.B) at $($pt.X),$($pt.Y))"
