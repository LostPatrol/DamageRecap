# Rasterize the instrument face, half-ring, enemy badges and lower trim for the UE cooker.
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

Write-RecapTexture 'T_Face' 456 304 {
    # Cut steel top edge with an amber warning tab.
    $body = [LinearGradientBrush]::new([Point]::new(0,0), [Point]::new(456,215),
        [Color]::FromArgb(248,47,43,39), [Color]::FromArgb(239,17,20,23))
    $graphics.FillRectangle($body, 0, 42, 456, 262)
    $body.Dispose()
    Add-RecapPolygon ([Color]::FromArgb(247,32,30,27)) @(14,0,456,0,456,44,0,44,0,14)
    Add-RecapPolygon $gold @(14,0,253,0,229,44,0,44,0,14)
    Add-RecapPolygon $gold @(259,0,267,0,243,44,235,44)
    Add-RecapPolygon ([Color]::FromArgb(145,$gold)) @(272,0,279,0,255,44,248,44)
    Add-RecapPolygon $gold @(278,0,456,0,456,2,277,2)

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

    # A separate line for the fatal hit or the selected historical interval.
    Add-RecapPolygon $gold @(428,19,442,19,435,26)
    $rule = [Pen]::new([Color]::FromArgb(74,$steel),1.4)
    $graphics.DrawLine($rule,20,218,436,218)
    $graphics.DrawLine($rule,0,257,456,257)
    $rule.Dispose()
    $sight = [Pen]::new($gold,2)
    $graphics.DrawEllipse($sight,23,231,14,14)
    $graphics.DrawLine($sight,19,238,26,238)
    $graphics.DrawLine($sight,34,238,41,238)
    $graphics.DrawLine($sight,30,227,30,234)
    $graphics.DrawLine($sight,30,242,30,249)
    $sight.Dispose()

    # The entire strip is a single target. Keep the key and mouse glyphs fixed.
    Add-RecapPolygon ([Color]::FromArgb(20,$gold)) @(0,258,456,258,456,304,0,304)
    $graphics.TranslateTransform(0,38)
    Add-RecapPolygon $gold @(19,231,56,231,56,255,19,255)
    $graphics.TranslateTransform(36,0)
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

# Compact-only shell with an unmarked dial.
Write-RecapTexture 'T_Brief' 456 274 {
    $body = [LinearGradientBrush]::new([Point]::new(0,0), [Point]::new(456,210),
        [Color]::FromArgb(246,41,39,36), [Color]::FromArgb(241,16,19,23))
    $graphics.FillRectangle($body,0,36,456,238)
    $body.Dispose()

    # Cut hazard plate with a short pulse insignia and paired group and time selectors.
    Add-RecapPolygon ([Color]::FromArgb(246,26,26,25)) @(12,0,456,0,456,38,0,38,0,12)
    Add-RecapPolygon $gold @(12,0,218,0,197,38,0,38,0,12)
    Add-RecapPolygon $gold @(224,0,231,0,210,38,203,38)
    Add-RecapPolygon ([Color]::FromArgb(140,$gold)) @(237,0,242,0,221,38,216,38)
    Add-RecapPolygon ([Color]::FromArgb(180,$gold)) @(242,0,456,0,456,2,241,2)
    Add-RecapPolygon $ink @(14,19,22,5,38,5,46,19,38,33,22,33)
    Add-RecapPolygon $gold @(18,18,25,18,28,10,33,22,35,18,42,18,42,21,37,21,32,28,28,17,27,21,18,21)
    # Equal cut-corner buttons. The inset labels and hit boxes live in MakeBrief.
    foreach ($left in 242,345) {
        $selector = $graphics.Save()
        $graphics.TranslateTransform($left,0)
        Add-RecapPolygon ([Color]::FromArgb(55,$gold)) @(6,6,98,6,98,26,92,32,0,32,0,12)
        Add-RecapPolygon ([Color]::FromArgb(255,42,39,32)) @(7,7,97,7,97,25,91,31,1,31,1,13)
        $graphics.Restore($selector)
    }
    # Draw both arrows so that the symbol is independent of the game's fallback font.
    Add-RecapPolygon $gold @(315,15,324,15,324,12,330,16,324,20,324,17,315,17)
    Add-RecapPolygon $gold @(330,21,321,21,321,18,315,22,321,26,321,23,330,23)
    $clock = [Pen]::new($gold,1.8)
    $graphics.DrawEllipse($clock,353,12,14,14)
    $graphics.DrawLines($clock,[Point[]]@([Point]::new(360,14),[Point]::new(360,19),[Point]::new(364,21)))
    $clock.Dispose()
    Add-RecapPolygon $gold @(423,17,435,17,429,23)

    # Two-point outer rim around the 68-point arc. The center stays at (94,119).
    $graphics.FillEllipse([Brushes]::Black,24,49,140,140)
    $dial = [SolidBrush]::new([Color]::FromArgb(23,25,27))
    $graphics.FillEllipse($dial,40,65,108,108)
    $dial.Dispose()

    # Leave the right half neutral for the actual source tint.
    Add-RecapPolygon ([Color]::FromArgb(14,$gold)) @(0,200,166,200,146,238,0,238)
    $rule = [Pen]::new([Color]::FromArgb(53,$steel),1.2)
    $graphics.DrawLine($rule,18,200,438,200)
    $graphics.DrawLine($rule,0,238,456,238)
    $rule.Dispose()
    $sight = [Pen]::new($gold,2)
    $graphics.DrawEllipse($sight,22,212,14,14)
    $graphics.DrawLine($sight,18,219,25,219)
    $graphics.DrawLine($sight,33,219,40,219)
    $graphics.DrawLine($sight,29,208,29,215)
    $graphics.DrawLine($sight,29,223,29,230)
    $sight.Dispose()

    # Muted keycap and left mouse hint keep the footer visually secondary.
    Add-RecapPolygon ([Color]::FromArgb(246,24,25,26)) @(0,239,456,239,456,274,0,274)
    $key = [Pen]::new([Color]::FromArgb(159,$steel),1.5)
    $graphics.DrawRectangle($key,19,247,32,20)
    $key.Dispose()
    $mouse = [Pen]::new([Color]::FromArgb(216,$steel),1.6)
    $graphics.DrawArc($mouse,421,247,14,14,180,180)
    $graphics.DrawArc($mouse,421,253,14,14,0,180)
    $graphics.DrawLine($mouse,421,254,421,260)
    $graphics.DrawLine($mouse,435,254,435,260)
    $graphics.DrawLine($mouse,421,256,435,256)
    $graphics.DrawLine($mouse,428,247,428,256)
    $mouse.Dispose()
    Add-RecapPolygon $gold @(422,255,423,251,427,248,427,255)
}

Write-RecapTexture 'T_Arc' 140 140 {
    # One half can sweep either side of the dial using only stock Slate transforms.
    $arc = [Pen]::new([Color]::White,12)
    $graphics.DrawArc($arc,10,10,120,120,90,180)
    $arc.Dispose()
}

Write-RecapTexture 'T_BriefArc' 140 140 {
    # Grow outwards by two points. Keep the same inner radius for long totals.
    $arc = [Pen]::new([Color]::White,14)
    $graphics.DrawArc($arc,9,9,122,122,90,180)
    $arc.Dispose()
}

Write-RecapTexture 'T_Trim' 456 10 {
    Add-RecapPolygon ([Color]::FromArgb(246,24,25,26)) @(0,0,456,0,446,10,0,10)
    Add-RecapPolygon $gold @(0,7,72,7,69,10,0,10)
}

# Hub title plate and small symbols. Text, values and interactive elements are live Slate controls.
Write-RecapTexture 'T_Hub' 1080 96 {
    Add-RecapPolygon ([Color]::FromArgb(37,34,29)) @(14,0,1080,0,1080,48,0,48,0,14)
    Add-RecapPolygon $gold @(14,0,298,0,272,48,0,48,0,14)
    Add-RecapPolygon $gold @(305,0,314,0,288,48,279,48)
    Add-RecapPolygon ([Color]::FromArgb(158,$gold)) @(320,0,327,0,301,48,294,48)
    Add-RecapPolygon $gold @(325,0,1080,0,1080,2,324,2)
    Add-RecapPolygon $ink @(17,24,27,7,47,7,57,24,47,41,27,41)
    Add-RecapPolygon $gold @(21,23,30,23,35,12,40,28,44,23,53,23,53,26,45,26,39,35,34,20,32,26,21,26)
    $pen = [Pen]::new($gold,2.4)
    $graphics.DrawEllipse($pen,5,53,20,20)
    $graphics.DrawLines($pen,[Point[]]@([Point]::new(15,56),[Point]::new(15,63),[Point]::new(21,66)))
    $pen.Dispose()
    Add-RecapPolygon ([ColorTranslator]::FromHtml('#FF6958')) @(41,52,49,52,49,59,56,59,56,67,49,67,49,74,41,74,41,67,34,67,34,59,41,59)
    Add-RecapPolygon ([ColorTranslator]::FromHtml('#50D5FF')) @(64,54,75,51,86,54,86,63,83,69,75,76,67,69,64,63)
    Add-RecapPolygon $ink @(69,58,75,56,81,58,81,63,79,67,75,70,71,67,69,63)
    Add-RecapPolygon $ink @(99,54,114,63,99,72)
    Add-RecapPolygon $ink @(127,54,133,54,133,72,127,72)
    Add-RecapPolygon $ink @(137,54,143,54,143,72,137,72)
    foreach ($n in 0..3) {
        $x = 153+6*$n
        $y = @(63,56,51,60)[$n]
        Add-RecapPolygon $gold @($x,$y,($x+4),$y,($x+4),74,$x,74)
    }
    Add-RecapPolygon $gold @(189,59,201,59,195,66)
    Add-RecapPolygon $gold @(217,55,222,55,231,63,222,71,217,71,225,63)
    Add-RecapPolygon $gold @(263,55,258,55,249,63,258,71,263,71,255,63)
    $reset = [Pen]::new($gold,2.6)
    $graphics.DrawArc($reset,276,54,18,18,216,290)
    $reset.Dispose()
    Add-RecapPolygon $gold @(275,52,275,62,285,62)
}

& "$PSScriptRoot/Draw-Badges.ps1"
