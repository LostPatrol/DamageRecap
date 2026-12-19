# Original one-color enemy profiles and missing-source marks. Draw-Hud supplies the rasterizer.
using namespace System.Drawing
using namespace System.Drawing.Drawing2D

# Cell and grid dimensions must match PureRecapBadges.inl.
$badgeColumns = 5
$badgeRows = 5
# Each outline is measured on a 48-unit grid, including the transparent gutter.
$designSide = 48

# Place one isolated symbol without changing the drawing state for its neighbors.
function Add-RecapBadge([int]$Slot, [scriptblock]$Draw) {
    $state = $graphics.Save()
    $graphics.TranslateTransform(($Slot % $badgeColumns) * $cell, [Math]::Floor($Slot / $badgeColumns) * $cell)
    $graphics.ScaleTransform($cell / $designSide, $cell / $designSide)
    try { & $Draw } finally { $graphics.Restore($state) }
}

# Each contour starts with M, followed by line endpoints or cubic curves (C).
# Nested contours are transparent. Separate calls layer opaque shapes.
function Add-BadgePath([string]$Outline) {
    $path = [GraphicsPath]::new([FillMode]::Alternate)
    try {
        $tokens = $Outline.Trim() -split '\s+'
        $i = 0
        while ($i -lt $tokens.Count) {
            if ($tokens[$i] -eq 'M') {
                $path.CloseFigure()
                $i++
                $x = [float]$tokens[$i++]
                $y = [float]$tokens[$i++]
            } elseif ($tokens[$i] -eq 'C') {
                $i++
                $path.AddBezier($x, $y, [float]$tokens[$i], [float]$tokens[$i+1],
                    [float]$tokens[$i+2], [float]$tokens[$i+3], [float]$tokens[$i+4], [float]$tokens[$i+5])
                $i += 6
                $x = [float]$tokens[$i-2]
                $y = [float]$tokens[$i-1]
            } else {
                $path.AddLine($x, $y, [float]$tokens[$i], [float]$tokens[$i+1])
                $x = [float]$tokens[$i++]
                $y = [float]$tokens[$i++]
            }
        }
        $path.CloseFigure()
        $graphics.FillPath([Brushes]::White, $path)
    } finally { $path.Dispose() }
}

$badgeShapes = {
    # Grunt. Rounded abdomen, small rear legs and long angled forelegs.
    Add-RecapBadge 0 {
        Add-BadgePath 'M 5 14 6 8 C 9 3 19 2 24 7 27 12 18 11 11 16
            M 13 17 19 13 28 14 34 21 30 26 30 23 27 27 26 23 22 27 21 23 18 25 12 22
            M 14 24 21 29 20 31 23 32 23 37 28 45 21 42 15 33 13 29 10 35 10 42 6 35 9 27
            M 10 17 5 23 4 32 1.5 26 3 19 7 16
            M 27 9 35 11 42 18 41 20 45 27 46 37 41 32 38 25 39 23 35 21 31 19
            M 24 30 31 28 35 24 34 31 28 35 29 31'
    }
    # Slasher. Serrated white ridges sweep into twin scythe blades.
    Add-RecapBadge 1 {
        Add-BadgePath 'M 12 13 10 6 15 9 19 3 27 5 29 9 34 6 31 13 24 10 21 14 16 11
            M 15 17 23 14 31 16 34 23 29 28 30 22 26 25 24 21 21 25 19 21 17 27 14 23
            M 18 29 24 32 30 29 27 35 21 35'
        Add-BadgePath 'M 2 25 4 16 2 12 7 14 8 7 13 17 11 22 7 20
            C 6 27 10 36 18 46 9 41 5 35 1 29 4 28
            M 33 7 39 12 43 10 42 18 46 16 44 24 47 27 43 28
            C 42 36 36 42 30 46 37 34 39 25 36 21 31 15'
    }
    # Guard. Stacked head plates between two scalloped shields.
    Add-RecapBadge 2 {
        Add-BadgePath 'M 10 11 14 5 20 7 24 3 28 7 34 5 38 11 30 12 24 10 18 12
            M 14 14 24 12 34 14 30 22 24 17 18 22
            M 18 25 24 20 30 25 27 31 24 27 21 31
            M 18 33 24 37 30 33 27 41 21 41'
        Add-BadgePath 'M 2 14 10 13 16 22 15 36 10 44 4 39 5 35 1 31 3 26 1 21 5 21
            M 6 23 12 26 12 34 9 28
            M 46 14 38 13 32 22 33 36 38 44 44 39 43 35 47 31 45 26 47 21 43 21
            M 42 23 36 26 36 34 39 28'
    }
    # Cell 3 stays unused to preserve the existing slots for the remaining sources.
    # Praetorian. A stepped shell in three-quarter view with the heavy near leg in front.
    Add-RecapBadge 4 {
        Add-BadgePath 'M 3 20 6 12 9 14 12 6 18 9 22 4 30 8 33 15 25 12 20 16 15 13 13 19 8 17 5 24
            M 2 26 9 20 11 25 9 30 7 39 4 33
            M 15 21 17 16 22 19 26 15 32 18 35 24 28 21 26 24 22 23 19 27
            M 12 30 14 23 21 28 25 27 26 32 30 36 27 44 20 42 19 37 14 35
            M 17 30 22 32 25 39 21 36
            M 29 25 34 26 38 30 36 37 33 31 30 33
            M 34 13 41 16 45 23 44 26 46 32 44 36 39 28 37 21'
    }
    # Oppressor. Tall broken crown, hooked tusks and a broad plated shovel.
    Add-RecapBadge 5 {
        Add-BadgePath 'M 3 6 C 5 11 10 14 12 12 13 1 19 10 24 3 25 9 29 8 26 14 33 11 30 17 23 18 14 25 6 21 2 15 6 17
            M 11 17 18 15 23 11 20 18 14 21
            M 5 24 12 28 8 39 3 34
            M 17 27 24 20 32 20 34 16 39 23 44 26 40 29 46 37 38 35 35 30 30 30 31 38 26 45 19 41 14 34 10 33
            M 20 30 27 24 34 24 27 27
            M 17 33 23 33 27 40 23 37
            M 33 34 39 40 43 41 36 43'
    }
    # Warden. A tall, segmented orb in the fork of the rear carapace.
    Add-RecapBadge 6 {
        Add-BadgePath 'M 9 14 C 5 8 9 2 16 2 14 7 15 15
            M 17 14 16 8 19 2 C 23 2 26 7 25 12
            M 1 9 8 15 13 18 26 14 30 7 30 16 33 13 30 20 23 27 15 29 8 25 5 19 9 21
            M 10 20 17 22 26 17 21 24 16 25
            M 21 31 30 22 35 22 40 27 35 26 35 32 30 28 29 37 34 45 26 41 21 35
            M 35 19 41 21 46 38 40 33 38 25
            M 9 29 17 31 12 34 8 41 7 34 M 15 36 19 33 21 42'
    }
    # Stalker. A raked back, low cluster of horns and two extended pale blades.
    Add-RecapBadge 7 {
        Add-BadgePath 'M 2 23 5 16 2 16 13 9 10 6 19 7 24 11 29 8 28 14 34 9 34 16 40 15 36 22
            32 20 35 26 30 24 27 32 23 26 21 18 14 14 10 18
            M 9 21 14 17 19 20 18 26 12 27 6 36 4 30
            M 16 29 21 25 22 31 17 37
            M 26 34 32 27 36 28 C 39 31 43 39 42 45 36 36 33 34
            M 39 21 43 20 46 37 42 30'
    }
    # Exploder. A high cluster of blisters and two smaller growths at the knees.
    Add-RecapBadge 8 {
        Add-BadgePath 'M 6 20 C 1 18 2 9 8 9 C 8 3 16 1 20 5 C 28 3 31 11 27 16
            C 33 20 28 27 22 25 17 26 C 12 31 6 29 6 23
            M 10 9 16 6 20 8 14 10 11 16 8 15
            M 14 19 20 17 23 11 23 19 18 22
            M 4 31 9 29 7 34 6 41 2 36
            M 13 31 C 13 26 22 26 23 33 20 44 16 39 17 35
            M 22 29 30 24 35 27 36 33 31 31 28 36 26 32
            M 32 22 C 33 17 41 17 42 24 42 29 46 39 39 34 37 27'
    }
    # Bulk detonator. Billowing crown, broken pressure ring and flared dust column.
    Add-RecapBadge 9 {
        Add-BadgePath 'M 8 21 C 1 21 0 12 7 11 C 7 6 12 4 16 6
            C 19 0 29 0 32 6 C 37 4 42 7 41 11 C 49 13 46 21 40 21
            C 38 25 33 25 30 23 C 26 28 20 27 17 23 C 13 25 9 24 8 21
            M 6 16 C 7 12 10 11 13 12 C 14 9 17 8 20 9 16 11 15 15 10 15 7 18
            M 16 19 C 22 17 22 10 29 13 C 28 9 37 9 40 16 35 13 32 14 31 17
            C 23 15 24 24 16 19'
        Add-BadgePath 'M 17 26 23 29 31 26 28 31 30 37 36 39 26 39 24 36 22 39 14 40 19 35
            M 15 28 C 0 31 17 32 19 33 C 0 37 -3 27 15 28
            M 32 28 C 51 27 48 37 30 33 C 36 32 47 31 32 28
            M 2 45 6 41 10 42 14 39 20 42 26 40 33 42 38 40 41 42 46 45'
    }
    # Menace. A swept-back fin shelters a bank of glowing sacs and a hooked snout.
    Add-RecapBadge 10 {
        Add-BadgePath 'M 2 11 8 11 14 7 21 8 26 5 38 14 29 13 36 19 27 17 17 18 9 22
            M 9 15 18 10 24 11 16 13
            M 5 22 15 20 23 21 29 19 34 24 41 23 46 27 40 27 43 31 36 29 33 34 26 30 21 35 10 32
            M 9 24 C 13 20 20 24 16 29 13 30 10 28
            M 21 24 25 22 28 25 25 29 21 28
            M 14 35 19 36 12 43 M 23 36 28 32 25 40 21 44 M 31 36 36 33 37 41'
    }
    # Dreadnought. Flared dorsal blades and an overhanging armored skull.
    Add-RecapBadge 11 {
        Add-BadgePath 'M 2 11 10 11 4 5 16 8 14 2 23 6 26 10 31 9 30 13 39 14 36 18 41 19 40 21 46 24
            40 25 45 30 39 30 36 38 34 30 29 33 32 27 24 24 16 28 10 22 2 21 9 17
            M 10 12 17 13 21 16 28 19 20 19
            M 27 20 33 21 37 25 32 24
            M 4 24 14 29 10 39 8 34 4 32
            M 14 33 19 29 21 36 18 42
            M 20 28 26 26 31 32 30 35 34 44 26 40 25 36 22 36'
    }
    # Mactera spawn. Two wing planes, notched face and the pointed lower sac.
    Add-RecapBadge 12 {
        Add-BadgePath 'M 18 22 C 12 16 4 10 2 3 10 5 17 11 22 20
            M 23 18 20 8 22 2 27 7 27 14 31 10 28 18
            M 15 23 11 19 2 19 6 23 13 26
            M 8 29 16 23 24 21 31 17 37 21 43 21 40 25 46 29 39 33 39 29 34 31 30 37 28 32
            25 39 18 46 16 39 11 36 11 32 4 33
            M 16 28 22 26 19 31 21 37 16 34
            M 28 24 33 21 38 25 32 24'
    }
    # Grabber. Narrow wings and dangling jointed claws with space between them.
    Add-RecapBadge 13 {
        Add-BadgePath 'M 21 18 C 13 13 10 9 9 2 15 5 24 16
            M 24 12 25 3 28 2 29 10 27 16
            M 18 18 9 14 2 16 5 20 15 22
            M 6 25 16 20 26 18 31 14 33 18 38 19 45 25 41 25 43 29 38 28 38 32 35 27 30 26 28 29 22 26 14 31
            M 22 22 29 20 35 22 28 23 26 25
            M 12 30 17 29 15 36 22 41 19 44 10 38
            M 20 28 25 29 23 35 28 38 23 39 18 35
            M 31 27 35 29 40 37 36 44 30 45 34 38
            M 11 29 7 34 4 31 7 28'
    }
    # Bomber. A hanging payload dominates the side silhouette on all variants.
    Add-RecapBadge 14 {
        Add-BadgePath 'M 20 17 C 17 11 8 9 3 10 8 14 17 19
            M 21 15 18 8 12 3 22 5 26 13
            M 27 13 C 30 7 34 4 40 2 36 9 29 15
            M 2 27 9 20 18 21 28 16 36 17 38 20 43 21 41 23 46 28 40 27 38 31 35 26 32 30 30 24
            23 24 18 29 12 36 7 34 7 27
            M 9 25 16 23 11 30
            M 18 33 23 26 29 27 33 32 C 37 38 32 44 25 46 19 41
            M 22 33 27 29 24 35 26 41 22 39'
    }
    # Tri-jaw. A narrow spiked head with three distinct forward-pointing prongs.
    Add-RecapBadge 15 {
        Add-BadgePath 'M 16 19 C 12 16 9 7 10 3 15 5 20 17
            M 21 17 21 9 27 2 26 13
            M 13 21 5 15 2 16 3 22 10 26
            M 6 34 9 28 19 19 22 20 27 16 28 18 32 12 32 19 45 19 38 23 29 23 37 26 47 25
            43 30 34 30 27 27 33 33 41 34 33 37 23 32 23 39 18 43 20 36 14 39 12 44 8 40 11 34
            M 12 31 20 24 27 22 22 28 17 28'
    }
    # Web spitter. The spines surround a web with six open cells.
    Add-RecapBadge 16 {
        Add-BadgePath 'M 6 14 8 6 12 11 17 4 20 9 24 3 27 10 35 6 34 14 40 20 36 25
            32 22 21 23 16 29 14 34 9 40 8 31 10 25 6 24 3 32 2 24
            M 10 15 17 11 23 15 28 12 30 18 19 18 14 23'
        $state = $graphics.Save()
        $graphics.TranslateTransform(32,34)
        for ($i=0; $i -lt 6; $i++) {
            Add-BadgePath 'M -1.4 -13 1.4 -13 1.4 -10 10 -5 9 -3 1.4 -6.8 1.4 -2 3 0 -1.4 1'
            $graphics.RotateTransform(60)
        }
        $graphics.Restore($state)
    }
    # Acid spitter. Angular dorsal plates over a low snout and a falling drop.
    Add-RecapBadge 17 {
        Add-BadgePath 'M 5 19 5 10 9 12 14 5 15 10 21 5 25 12 29 8 29 11 34 9 32 15 40 18
            44 23 40 23 38 28 33 22 29 25 23 22 20 27 13 25 10 29 6 28 2 36 2 26
            M 9 17 16 14 23 18 17 17 11 22
            M 14 29 21 29 26 24 29 27 24 33 21 33 13 42 13 34 M 25 35 29 30 28 39
            M 38 30 C 41 34 45 37 44 41 C 42 48 31 46 32 40 34 36
            M 35 39 38 36 37 41 39 43 35 42'
    }
    # Septic spreader. Three dorsal vents and a bulging abdomen behind paired spears.
    Add-RecapBadge 18 {
        Add-BadgePath 'M 3 7 9 3 16 4 22 9 28 9 33 16 32 21 40 24 46 36 37 30 31 29 28 34
            25 30 22 37 20 33 17 40 15 31 C 6 30 2 22 3 14
            M 7 8 12 6 15 11 10 13
            M 16 13 21 11 24 16 19 18
            M 25 19 30 17 30 22 26 23
            M 6 14 C 9 20 15 24 20 27 10 25
            M 27 26 35 28 39 38 39 45 32 36 M 22 39 27 34 26 43'
    }
    # Missing artwork. A bold question mark knocked out of a clipped plate.
    Add-RecapBadge 19 {
        Add-BadgePath 'M 5 13 14 4 34 4 43 13 43 35 34 44 14 44 5 35
            M 13 18 C 14 6 34 6 35 17 C 36 25 27 25 27 30 20 30
            C 19 23 29 22 28 17 C 28 13 20 13 20 18
            M 20 33 27 33 27 39 20 39'
    }
    # Stabber vines. Two raised hooks and the low third spear emerge from a rocky collar.
    Add-RecapBadge 20 {
        Add-BadgePath 'M 7 44 4 39 8 34 14 36 10 30 15 31
            C 19 24 16 19 12 15 8 16 10 12 8 8 3 5 11 5 15 9 14 12
            C 20 17 22 22 20 29 24 19 21 16 26 16 28 13 23 9 20 9 15 2
            C 34 4 36 12 32 20 35 24 29 23 23 34 32 29 33 24 38 26 39 22 35 18 36 14
            45 9 42 16 46 20 43 28 36 31 35 35 32 32 28 36 37 35 41 43 31 42 27 46 19 43 15 46
            M 12 38 22 40 31 37 25 43 17 42'
    }
    # Aggregated rows are known amounts, kept visually distinct from missing art.
    Add-RecapBadge 21 {
        Add-BadgePath 'M 4 21 6 19 12 19 14 21 14 27 12 29 6 29 4 27
            M 19 21 21 19 27 19 29 21 29 27 27 29 21 29 19 27
            M 34 21 36 19 42 19 44 21 44 27 42 29 36 29 34 27'
    }
    # Brood nexus. Stagger the swollen nests under the hollow lip and splayed roots.
    Add-RecapBadge 22 {
        Add-BadgePath 'M 9 36 7 30 10 24 9 17 13 10 18 7 C 25 0 33 0 37 7 38 16 41 21 38 23
            37 31 34 36 C 42 34 45 40 46 44 39 39 33 40 26 43 22 41 17 42 12 39 7 40 2 44 4 38
            M 17 10 23 6 30 5 34 8 31 13 23 14 18 13
            M 14 12 18 16 30 17 36 13 33 19 26 21 18 19
            M 17 23 24 21 22 27 16 29 13 26
            M 28 24 C 35 18 38 29 32 31 26 28
            M 11 30 17 32 22 30 20 36 15 37 11 35
            M 24 32 28 35 33 33 29 39 25 38'
        Add-BadgePath 'M 14 37 20 39 17 41 14 46 11 43 M 29 37 35 39 39 46 31 42'
    }
    # Stingtail. Curl the segmented tail back over the two upturned tusks.
    Add-RecapBadge 23 {
        Add-BadgePath 'M 4 22 2 14 6 7 13 4 19 6 17 11 22 18 16 15 12 11 9 14 11 21 M 6 12 9 9 13 8 9 11
            M 2 23 7 24 11 21 15 27 19 22 19 27 25 23 24 19 30 21 36 14 35 22
            40 24 46 20 42 28 34 27 30 30 37 32 46 30 40 36 33 36 27 32 23 35 22 31 16 34 8 31
            M 9 27 14 29 18 29 13 31
            M 14 35 18 34 11 43 10 39 M 22 34 26 35 23 45 21 41 M 29 36 34 38 36 43'
    }
    # Spitball Infector. Keep the empty space between the raised palate and downturned lip.
    Add-RecapBadge 24 {
        Add-BadgePath 'M 10 8 18 11 24 10 22 7 28 9
            C 30 5 36 2 42 2 35 7 32 12 33 16 37 20 36 23 32 25 31 18 27 19
            C 20 24 21 26 27 30 30 35 19 32 12 28 10 22 14 16 9 14 14 13
            M 15 14 22 14 29 10 26 16 20 18
            M 15 20 C 17 26 20 28 25 31 17 29 14 25'
        Add-BadgePath 'M 9 27 C 18 36 30 34 38 41 30 41 20 38 28 42 36 46 23 45 18 42 10 44 14 38'
    }
}

# Rasterize the same outlines at both display sizes, keeping HUD and export UVs unchanged.
$cell = 24
Write-RecapTexture 'T_Badges' ($cell * $badgeColumns) ($cell * $badgeRows) $badgeShapes
$cell = 48
Write-RecapTexture 'T_TopBadges' ($cell * $badgeColumns) ($cell * $badgeRows) $badgeShapes
