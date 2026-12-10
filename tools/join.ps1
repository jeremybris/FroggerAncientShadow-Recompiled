# Join shots\<a>.png ... side by side (each 480 wide, own aspect) into shots\<Out>.png
param([string]$Names, [string]$Out = "join")
$r = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Drawing
$n = $Names.Split(','); $s = New-Object Drawing.Bitmap (480 * $n.Count), 360
$g = [Drawing.Graphics]::FromImage($s); $g.Clear([Drawing.Color]::DimGray)
for ($i = 0; $i -lt $n.Count; $i++) { $img = [Drawing.Image]::FromFile("$r\shots\$($n[$i]).png"); $h = [int](480 * $img.Height / $img.Width); $g.DrawImage($img, 480 * $i, 0, 480, $h); $img.Dispose() }
$g.Dispose(); $s.Save("$r\shots\$Out.png"); $s.Dispose(); "saved"
