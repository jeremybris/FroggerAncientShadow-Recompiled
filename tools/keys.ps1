# Focus the game window and press keys: -Keys "ENTER,wait:2000,DOWN,SPACE" (each held 120 ms). Only sends while the game is in front.
param([string]$Keys)
Add-Type -Namespace N -Name K -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
[DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
'@
$vk = @{ ENTER = 0x0D; F3 = 0x72; SPACE = 0x20; UP = 0x26; DOWN = 0x28; LEFT = 0x25; RIGHT = 0x27; BACK = 0x08; ESC = 0x1B; Z = 0x5A; X = 0x58; C = 0x43; V = 0x56; W = 0x57; A = 0x41; S = 0x53; D = 0x44 }
$p = Get-Process Frogger -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $p) { "game not running"; exit 1 }
foreach ($k in $Keys.Split(',')) {
    if ($k -like 'wait:*') { Start-Sleep -Milliseconds ([int]$k.Substring(5)); continue }
    [void][N.K]::SetForegroundWindow($p.MainWindowHandle); Start-Sleep -Milliseconds 80
    if ([N.K]::GetForegroundWindow() -ne $p.MainWindowHandle) { "game window is not in front, not sending $k"; continue }
    [N.K]::keybd_event([byte]$vk[$k], 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 200
    [N.K]::keybd_event([byte]$vk[$k], 0, 2, [UIntPtr]::Zero); Start-Sleep -Milliseconds 150
}
"sent"
