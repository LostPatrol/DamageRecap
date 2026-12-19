# Author, cook and verify the Blueprint HUD and its original textures.
#Requires -Version 7.4
param([string]$BuildRoot = "$env:LOCALAPPDATA/DRGModBuild/DamageRecap", [switch]$Package, [string]$VerifiedPak)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$root = Split-Path -Parent $PSScriptRoot

# Package the exact Pak tested in game when a verified path is supplied.
function Write-PurePackage($PakPath) {
    $dist = Join-Path $root 'dist'
    $null = New-Item -ItemType Directory -Path $dist -Force
    # Rename the package only. Keep the asset paths stable for saved HUD preferences.
    $output = Join-Path $dist 'DamageRecap-1.3.0-test.7.zip'
    $staged = Join-Path $dist ([IO.Path]::GetRandomFileName())
    try {
        $archive = [IO.Compression.ZipFile]::Open($staged, [IO.Compression.ZipArchiveMode]::Create)
        try {
            $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $PakPath,
                'DamageRecap_P.pak', [IO.Compression.CompressionLevel]::Optimal)
            $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $root 'LICENSE'),
                'LICENSE', [IO.Compression.CompressionLevel]::Optimal)
        } finally { $archive.Dispose() }
        [IO.File]::Move($staged, $output, $true)
    } finally {
        if (Test-Path -LiteralPath $staged) { Remove-Item -LiteralPath $staged }
    }
    Get-FileHash -LiteralPath $output -Algorithm SHA256
}

if ($VerifiedPak) {
    Write-PurePackage (Resolve-Path -LiteralPath $VerifiedPak).Path
    return
}

$fixture = Join-Path $root 'engine/FSD'
$engine = Join-Path $env:ProgramFiles 'Epic Games/UE_4.27/Engine'
$project = Join-Path $BuildRoot 'FSD.uproject'
$run = Join-Path $BuildRoot ('evidence-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$source = Join-Path $BuildRoot 'Source/FSD'
$null = New-Item -ItemType Directory -Path $source,$run -Force
# These editor interfaces are supplied at runtime only by the optional Mod Hub.
$devkit = Join-Path $BuildRoot 'Content/_ModHub'
$null = New-Item -ItemType Directory -Path $devkit -Force
$revision = 'd6ff9fac56abf15937a01824332aa970232768f6'
$hashes = @{
    IHub = 'C1AB428E26A86336B62D6CAB88DF85BA361863BE688D1E41FB3D8169FF75E069'
    IHubMod = 'F5BDEEB6A9D90D06BCE78CAED4E6F156101D22191C885B5D2965980CD776E7ED'
    IHubPageWidget = '77409B31C25966FEC0CC0E4A334AFC4EB172BB40542BAC3D7436ADA133911A41'
}
foreach ($name in $hashes.Keys) {
    $file = "$devkit/$name.uasset"
    if (!(Test-Path $file)) {
        Invoke-WebRequest "https://raw.githubusercontent.com/trumank/drg-mods/$revision/Content/_ModHub/$name.uasset" -OutFile $file
    }
    if ((Get-FileHash $file).Hash -ne $hashes[$name]) { throw "Unexpected editor interface in $file" }
}
& "$PSScriptRoot/Draw-Hud.ps1" -BuildRoot $BuildRoot
& "$PSScriptRoot/Draw-Share.ps1" -BuildRoot $BuildRoot
Copy-Item -LiteralPath "$fixture/FSD.uproject" -Destination $project -Force
Copy-Item -LiteralPath "$fixture/Source/FSDEditor.Target.cs" -Destination "$BuildRoot/Source" -Force
Get-ChildItem -LiteralPath "$fixture/Source/FSD" -File | Copy-Item -Destination $source -Force

# Record each engine tool's output independently of the packaged payload.
function Invoke-Stage($Tool, $Name, $Arguments) {
    & $Tool @Arguments *> "$run/$Name.log"
    if ($LASTEXITCODE) { Get-Content -LiteralPath "$run/$Name.log" -Tail 50 | Out-Host; throw "$Name failed in $run" }
}

Write-Host "Pure Pak evidence: $run"
$common = @($project,'-unattended','-nullrhi','-nosplash','-nosound','-nocrashreports')
$editor = Join-Path $engine 'Binaries/Win64/UE4Editor-Cmd.exe'
$author = $common + '-run=PureRecapAuthor'
Invoke-Stage "$engine/Build/BatchFiles/Build.bat" 'compile' @('FSDEditor','Win64','Development',"-Project=$project",'-WaitMutex','-NoHotReloadFromIDE')
Invoke-Stage $editor 'author' ($author + "-abslog=$run/author-editor.log")
if (!(Select-String -LiteralPath "$run/author-editor.log" -SimpleMatch 'DOWNED_RECAP_PURE_AUTHORED' -Quiet)) { throw 'Blueprint authoring did not finish.' }
$cook = Join-Path $run 'Cooked'
Invoke-Stage $editor 'cook' ($common + @('-run=Cook','-TargetPlatform=WindowsNoEditor','-NoDefaultMaps','-NoGameAlwaysCook',
    '-unversioned',"-CookDir=$BuildRoot/Content/DownedRecapPak","-OutputDir=$cook","-abslog=$run/cook-editor.log"))
Invoke-Stage $editor 'registry' ($author + @("-RegistryInput=$cook/FSD/AssetRegistry.bin","-RegistryOutput=$run/AssetRegistry.bin","-abslog=$run/registry-editor.log"))

$response = Join-Path $run 'PakFiles.txt'
$entries = @('"{0}/AssetRegistry.bin" "../../../FSD/AssetRegistry.bin"' -f $run)
foreach ($asset in 'InitCave','InitSpacerig','BP_RecapSettings','BP_LastRecap','WBP_PureDownedRecap',
    'BP_RecapHub','WBP_MissionPage','WBP_OptionsPage','WBP_HubCanvas','T_Hub','T_Face','T_Brief','T_Arc','T_BriefArc','T_Trim','T_Badges','T_TopBadges','T_Share') {
    foreach ($ext in 'uasset','uexp') {
        $relative = "Content/DownedRecapPak/$asset.$ext"
        $entry = Join-Path $cook "FSD/$relative"
        if (!(Test-Path -LiteralPath $entry -PathType Leaf)) { throw "Missing $entry" }
        $entries += '"{0}" "../../../FSD/{1}"' -f $entry,$relative
    }
    # Some target settings move UI texture data into a separate bulk file.
    $bulk = "Content/DownedRecapPak/$asset.ubulk"
    if (Test-Path -LiteralPath "$cook/FSD/$bulk") {
        $entries += '"{0}" "../../../FSD/{1}"' -f "$cook/FSD/$bulk",$bulk
    }
}
$entries | Set-Content -LiteralPath $response -Encoding utf8NoBOM
$pak = Join-Path $run 'DamageRecap_P.pak'
$unrealPak = Join-Path $engine 'Binaries/Win64/UnrealPak.exe'
Invoke-Stage $unrealPak 'pack' @($pak,"-Create=$response",'-abslog=NUL')
Invoke-Stage $unrealPak 'verify' @($pak,'-Test','-abslog=NUL')
Invoke-Stage $unrealPak 'list' @($pak,'-List','-abslog=NUL')
Copy-Item -LiteralPath $pak -Destination $BuildRoot -Force
Get-FileHash -LiteralPath (Join-Path $BuildRoot 'DamageRecap_P.pak')
if ($Package) { Write-PurePackage $pak }
