# Tile shots\<a>.png ... two per row at 640 wide into shots\<Out>.png
param([string]$Names, [string]$Out = "grid")
$r = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Drawing
$n = $Names.Split(','); $rows = [Math]::Ceiling($n.Count / 2)
$s = New-Object Drawing.Bitmap 1280, (480 * $rows); $g = [Drawing.Graphics]::FromImage($s); $g.Clear([Drawing.Color]::DimGray)
for ($i = 0; $i -lt $n.Count; $i++) { $img = [Drawing.Image]::FromFile("$r\shots\$($n[$i]).png"); $h = [int](640 * $img.Height / $img.Width); $g.DrawImage($img, 640 * ($i % 2), 480 * [Math]::Floor($i / 2), 640, $h); $img.Dispose() }
$g.Dispose(); $s.Save("$r\shots\$Out.png"); $s.Dispose(); "saved"
