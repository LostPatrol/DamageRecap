# Rasterize the original instrument face, half-ring and lower trim for the UE cooker.
using namespace System.Drawing
using namespace System.Drawing.Drawing2D
using namespace System.Drawing.Imaging
param([Parameter(Mandatory)][string]$BuildRoot)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
# Author at twice Slate's nominal size for high DPI displays.
$scale = 2
# Shared ink colors for the face and the illuminated control strip.
$gold = [ColorTranslator]::FromHtml('#FFC547')
$ink = [ColorTranslator]::FromHtml('#1A1816')
$steel = [ColorTranslator]::FromHtml('#B7B3A9')

# Render in logical points and pass straight-alpha BGRA pixels to the editor.
function Write-RecapTexture($Name, $Width, $Height, [scriptblock]$Draw) {
    $bitmap = [Bitmap]::new($Width * $scale, $Height * $scale, [PixelFormat]::Format32bppArgb)
    $graphics = [Graphics]::FromImage($bitmap)
    try {
        $graphics.SmoothingMode = [SmoothingMode]::AntiAlias
        $graphics.PixelOffsetMode = [PixelOffsetMode]::HighQuality
        $graphics.ScaleTransform($scale, $scale)
        & $Draw
        $rect = [Rectangle]::new(0,0,$bitmap.Width,$bitmap.Height)
        $data = $bitmap.LockBits($rect, [ImageLockMode]::ReadOnly, $bitmap.PixelFormat)
        try {
            $pixels = [byte[]]::new($data.Stride * $data.Height)
            [Runtime.InteropServices.Marshal]::Copy($data.Scan0, $pixels, 0, $pixels.Length)
            [IO.File]::WriteAllBytes("$BuildRoot/$Name.bgra", $pixels)
        } finally { $bitmap.UnlockBits($data) }
    } finally { $graphics.Dispose(); $bitmap.Dispose() }
}

# Keep sharp diagonals and small glyphs independent of the player's font.
function Add-RecapPolygon([Color]$Color, [float[]]$XY) {
    $brush = [SolidBrush]::new($Color)
    $points = for ($i = 0; $i -lt $XY.Length; $i += 2) { [PointF]::new($XY[$i], $XY[$i+1]) }
    try { $graphics.FillPolygon($brush, [PointF[]]$points) } finally { $brush.Dispose() }
}

Write-RecapTexture 'T_Face' 420 266 {
    # Cut steel top edge with an amber warning tab.
    $body = [LinearGradientBrush]::new([Point]::new(0,0), [Point]::new(420,215),
        [Color]::FromArgb(248,47,43,39), [Color]::FromArgb(239,17,20,23))
    $graphics.FillRectangle($body, 0, 42, 420, 224)
    $body.Dispose()
    Add-RecapPolygon ([Color]::FromArgb(247,32,30,27)) @(14,0,420,0,420,44,0,44,0,14)
    Add-RecapPolygon $gold @(14,0,253,0,229,44,0,44,0,14)
    Add-RecapPolygon $gold @(259,0,267,0,243,44,235,44)
    Add-RecapPolygon ([Color]::FromArgb(145,$gold)) @(272,0,279,0,255,44,248,44)
    Add-RecapPolygon $gold @(278,0,420,0,420,2,277,2)

    # Hexagonal pulse emblem and clock.
    Add-RecapPolygon $ink @(14,22,23,6,41,6,50,22,41,38,23,38)
    Add-RecapPolygon $gold @(18,21,26,21,30,12,35,26,38,21,46,21,46,24,40,24,34,33,30,20,28,24,18,24)
    $clock = [Pen]::new($gold,2.1)
    $graphics.DrawEllipse($clock,291,13,18,18)
    $graphics.DrawLines($clock,[Point[]]@([Point]::new(300,16),[Point]::new(300,22),[Point]::new(305,25)))
    $clock.Dispose()

    # The live half-rings rotate about (94,132) inside this graduated scale.
    $graphics.FillEllipse([Brushes]::Black, 25,63,138,138)
    $dial = [SolidBrush]::new([Color]::FromArgb(26,28,30))
    $graphics.FillEllipse($dial, 40,78,108,108)
    $dial.Dispose()
    $minor = [Pen]::new([Color]::FromArgb(135,$steel),1.35)
    $major = [Pen]::new($steel,2.3)
    $transform = $graphics.Save()
    $graphics.TranslateTransform(94,132)
    for ($tick = 0; $tick -lt 60; $tick++) {
        if ($tick % 5) { $graphics.DrawLine($minor,0,-71,0,-74) }
        else { $graphics.DrawLine($major,0,-71,0,-78) }
        $graphics.RotateTransform(6)
    }
    $graphics.Restore($transform)
    $minor.Dispose()
    $major.Dispose()

    # Outline of the final-hit reticle, health cross and shield.
    $sight = [Pen]::new($gold,2)
    $graphics.DrawEllipse($sight,194,65,14,14)
    $graphics.DrawLine($sight,190,72,197,72)
    $graphics.DrawLine($sight,205,72,212,72)
    $graphics.DrawLine($sight,201,61,201,68)
    $graphics.DrawLine($sight,201,76,201,83)
    $sight.Dispose()
    Add-RecapPolygon ([ColorTranslator]::FromHtml('#FF6958')) @(197,138,205,138,205,144,211,144,211,152,205,152,205,158,197,158,197,152,191,152,191,144,197,144)
    Add-RecapPolygon ([ColorTranslator]::FromHtml('#50D5FF')) @(191,175,201,172,211,175,210,187,201,194,192,187)
    Add-RecapPolygon ([Color]::FromArgb(28,66,83)) @(201,176,208,178,207,185,201,190)
    $rule = [Pen]::new([Color]::FromArgb(74,$steel),1.4)
    $graphics.DrawLine($rule,190,122,398,122)
    $graphics.DrawLine($rule,0,219,420,219)
    $rule.Dispose()

    # The entire strip is a single target. Keep the key and mouse glyphs fixed.
    Add-RecapPolygon ([Color]::FromArgb(20,$gold)) @(0,220,420,220,420,266,0,266)
    Add-RecapPolygon $gold @(19,231,56,231,56,255,19,255)
    $mouse = [Pen]::new($steel,2)
    $graphics.DrawArc($mouse,381,231,16,16,180,180)
    $graphics.DrawArc($mouse,381,238,16,16,0,180)
    $graphics.DrawLine($mouse,381,239,381,246)
    $graphics.DrawLine($mouse,397,239,397,246)
    $graphics.DrawLine($mouse,381,241,397,241)
    $graphics.DrawLine($mouse,389,231,389,241)
    $mouse.Dispose()
    Add-RecapPolygon $gold @(382,239,383,235,387,232,388,240)
}

Write-RecapTexture 'T_Arc' 140 140 {
    # One half can sweep either side of the dial using only stock Slate transforms.
    $arc = [Pen]::new([Color]::White,12)
    $graphics.DrawArc($arc,10,10,120,120,90,180)
    $arc.Dispose()
}

Write-RecapTexture 'T_Trim' 420 10 {
    Add-RecapPolygon ([Color]::FromArgb(246,24,25,26)) @(0,0,420,0,410,10,0,10)
    Add-RecapPolygon $gold @(0,7,72,7,69,10,0,10)
}
