# Capture my running game's own window with PrintWindow into shots\<Name>.png (640 wide); other windows on top do not matter.
param([string]$Name = "shot")
$r = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace N -Name P -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
'@
[void][N.P]::SetProcessDPIAware()
$p = Get-Process Frogger -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq "$r\port\bin\Frogger.exe" } | Select-Object -First 1
if (-not $p) { "game not running"; exit 1 }
$rc = New-Object N.P+RECT; [void][N.P]::GetClientRect($p.MainWindowHandle, [ref]$rc)
$bmp = New-Object Drawing.Bitmap $rc.R, $rc.B
$g = [Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc(); [void][N.P]::PrintWindow($p.MainWindowHandle, $dc, 3); $g.ReleaseHdc($dc); $g.Dispose()
$small = New-Object Drawing.Bitmap $bmp, 640, 480; $small.Save("$r\shots\$Name.png"); $bmp.Dispose(); $small.Dispose(); "saved shots\$Name.png"
