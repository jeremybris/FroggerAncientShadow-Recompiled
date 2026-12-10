# Tile shots\<Prefix>_NN.png into shots\<Prefix>_sheet.png, 5 per row, each labelled with its index.
param([string]$Prefix = "boot")
$r = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Drawing
$files = Get-ChildItem "$r\shots\${Prefix}_[0-9]*.png" | Sort-Object Name
$cols = 5; $rows = [Math]::Ceiling($files.Count / $cols)
$sheet = New-Object Drawing.Bitmap (320 * $cols), (240 * $rows)
$g = [Drawing.Graphics]::FromImage($sheet); $font = New-Object Drawing.Font "Consolas", 14
for ($i = 0; $i -lt $files.Count; $i++) {
    $img = [Drawing.Image]::FromFile($files[$i].FullName)
    $x = 320 * ($i % $cols); $y = 240 * [Math]::Floor($i / $cols)
    $g.DrawImage($img, $x, $y, 320, 240); $img.Dispose()
    $g.FillRectangle([Drawing.Brushes]::Black, $x, $y, 34, 22); $g.DrawString("$i", $font, [Drawing.Brushes]::Yellow, $x + 2, $y)
}
$g.Dispose(); $sheet.Save("$r\shots\${Prefix}_sheet.png"); $sheet.Dispose(); "saved ${Prefix}_sheet.png ($($files.Count) frames)"
