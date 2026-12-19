using namespace System.Drawing
using namespace System.Drawing.Drawing2D
using namespace System.Drawing.Imaging
param([Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing

# One atlas. Upper 1440x1080 is the card, below it are digits and bilingual captions.
$sheet=[Bitmap]::new(1440,4096,[PixelFormat]::Format32bppArgb)
$g=[Graphics]::FromImage($sheet)
$g.SmoothingMode=[SmoothingMode]::AntiAlias
$g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
function Ink($rgb){[ColorTranslator]::FromHtml("#$rgb")}
function Inscribe($s,$face,$size,$x,$y,$width,$height,$rgb='FFFFFF',$align='Near'){
    $style='Bold'
    $format=[StringFormat]::GenericTypographic.Clone()
    $format.FormatFlags=$format.FormatFlags -bor [StringFormatFlags]::NoWrap
    $format.Alignment=$align
    $format.LineAlignment='Center'
    $b=[SolidBrush]::new((Ink $rgb))
    do{
        $font=[Font]::new($face,[float]$size,[FontStyle]$style,[GraphicsUnit]::Pixel)
        if($g.MeasureString($s,$font,2000,$format).Width -le $width){break}
        $font.Dispose()
        $size--
    }while($size -gt 8)
    $g.DrawString($s,$font,$b,[RectangleF]::new($x,$y,$width,$height),$format)
    $font.Dispose();$b.Dispose();$format.Dispose()
}

function Copy-HudRegion($name,$width,$height,$sx,$sy,$sw,$sh,$x,$y,$w,$h){
    # Draw-Hud writes the same straight-alpha BGRA used by the Hub at 2x.
    $raw=[IO.File]::ReadAllBytes((Join-Path $BuildRoot "$name.bgra"))
    if($raw.Length -ne 16*$width*$height){throw "Unexpected size of $name"}
    $pin=[Runtime.InteropServices.GCHandle]::Alloc($raw,[Runtime.InteropServices.GCHandleType]::Pinned)
    try{
        $source=[Bitmap]::new((2*$width),(2*$height),(8*$width),[PixelFormat]::Format32bppArgb,$pin.AddrOfPinnedObject())
        try{
            $g.DrawImage($source,[Rectangle]::new($x,$y,$w,$h),(2*$sx),(2*$sy),(2*$sw),(2*$sh),[GraphicsUnit]::Pixel)
        }finally{$source.Dispose()}
    }finally{$pin.Free()}
}
function Block($color,$x,$y,$w,$h){
    $brush=[SolidBrush]::new((Ink $color))
    $g.FillRectangle($brush,$x,$y,$w,$h)
    $brush.Dispose()
}

try{
    Block 191817 0 0 1440 1080
    Copy-HudRegion T_Hub 1080 96 0 0 1080 48 0 0 1440 64
    Inscribe 'DAMAGE RECAP' 'Arial' 30 454 0 274 64 FFC547
    # The canvas copies this tile only when the local display name is unavailable.
    Inscribe 'DEEP ROCK GALACTIC' 'Arial' 24 725 3980 365 64 C9C8BF
    Copy-HudRegion T_Hub 1080 96 0 48 30 30 1230 10 44 44
    Block 292723 376 95 1032 88
    foreach($x in 716,1066){Block 494336 $x 109 2 60}
    Copy-HudRegion T_Hub 1080 96 150 48 30 30 376 199 42 42
    Block 292723 376 253 1032 100
    Block 494336 376 352 1032 2
    Block 494336 32 412 1376 2
    foreach($x in 32,736){
        Block 292723 $x 435 672 60
        Block FFC547 $x 435 7 60
    }
    # Full ring track, plus a slightly overlapping two-degree segment to tint and rotate.
    $track=[Pen]::new((Ink '484541'),26)
    $g.DrawEllipse($track,59,109,258,258)
    $track.Dispose()
    $segment=[Pen]::new([Color]::White,26)
    $g.DrawArc($segment,19,3819,258,258,-90.85,3.7)
    $segment.Dispose()
    Copy-HudRegion T_Badges 120 120 0 0 120 120 320 3800 240 240
    # Rasterize at final size to keep the small table values crisp.
    foreach($line in @(@(24,0,1080,44,34),@(26,0,1114,44,34),@(32,0,1148,44,40),
                       @(39,0,1188,44,48),@(68,576,3800,70,84),@(48,576,3884,70,84))){
        $size,$left,$top,$width,$height=$line
        foreach($i in 0..11){
            $fontSize=if($i -eq 11){[int]($size*0.78)}else{$size}
            Inscribe '0123456789:%'[$i].ToString() 'Arial' $fontSize ($left+$i*$width) $top $width $height FFFFFF Center
        }
    }

    # The rankings use fixed captions. Only the header can contain the local display name.
    $entries=[ordered]@{
        total=@('Damage','承伤'); hp=@('Health','生命')
        shield=@('Shield','护盾'); downs=@('Downs','倒地')
        timeline=@('MISSION TIMELINE','任务时间轴'); other=@('Other','其他')
        clean=@('No damage taken','全程无伤'); sources=@('BY SOURCE','按来源')
        types=@('BY TYPE','按类型'); title=@('LAST MISSION','上局复盘')
        amount=@('Damage','伤害量'); share=@('Share','占比'); rest=@('Remaining','其余合计')
    }

    $lang=Get-Content "$PSScriptRoot/../engine/FSD/Source/FSD/PureRecapLanguage.inl" -Raw
    $lang=$lang.Replace('{Unknown, TEXT(', '{TEXT("Unattributed"), TEXT(')
    foreach($match in [regex]::Matches($lang,'\{TEXT\("([^"]+)"\), (?:TEXT\("([^"]+)"\), )?TEXT\("([^"]+)"\)\}')){
        $key=$match.Groups[1].Value
        $en=$match.Groups[2].Value
        if(!$entries.Contains($key)){$entries[$key]=@(($en ? $en : $key),$match.Groups[3].Value)}
    }
    if($entries.Count -gt 142 -or !$entries.Contains('Friendly fire') -or !$entries.Contains('Glyphid Grunt')){throw 'Check share atlas dictionary'}
    $index=0
    foreach($key in $entries.Keys){
        foreach($language in 0,1){
            $face=if($language){'Microsoft YaHei'}else{'Arial'}
            $align=if($key -in 'total','amount','share'){'Center'}else{'Near'}
            $size=if($key -eq 'title'){34}elseif($key -in 'amount','share'){24}else{28}
            $top=1236+36*[math]::Floor($index/4)
            # The 34px YaHei title descends two pixels lower than the other captions.
            $baselineAdjust=if($key -eq 'title' -and $language){-2}else{0}
            Inscribe $entries[$key][$language] $face $size (($index%4)*360+1) ($top-8+$baselineAdjust) 358 52 FFFFFF $align
            $index++
        }
    }
    # Reject blank localized captions before cooking a player package.
    for($cell=0;$cell -lt $index;$cell++){
        $left=($cell%4)*360
        $top=1236+36*[math]::Floor($cell/4)
        # A transparent scanline on both sides prevents vertical bleed into adjacent labels.
        for($x=$left;$x -lt $left+360;$x++){
            if($sheet.GetPixel($x,$top).A -or $sheet.GetPixel($x,($top+35)).A){
                throw "Share caption touches a row boundary in cell $cell at x=$x"
            }
        }
        $painted=$false
        for($y=$top+5;$y -lt $top+32 -and !$painted;$y+=3){
            for($x=$left;$x -lt $left+350;$x+=3){
                if($sheet.GetPixel($x,$y).A -gt 80){$painted=$true;break}
            }
        }
        if(!$painted){throw "Empty share caption $cell"}
    }
    $entries.Keys | Set-Content "$BuildRoot/ShareKeys.txt" -Encoding utf8NoBOM
    $data=$sheet.LockBits([Rectangle]::new(0,0,1440,4096),[ImageLockMode]::ReadOnly,$sheet.PixelFormat)
    try{
        $pixels=[byte[]]::new($data.Stride*$data.Height)
        [Runtime.InteropServices.Marshal]::Copy($data.Scan0,$pixels,0,$pixels.Length)
        [IO.File]::WriteAllBytes("$BuildRoot/T_Share.bgra",$pixels)
    }finally{$sheet.UnlockBits($data)}
}finally{$g.Dispose();$sheet.Dispose()}
