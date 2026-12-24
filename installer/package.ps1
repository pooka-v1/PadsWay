#requires -Version 5.1
<#
.SYNOPSIS
    Builds the PadsWay distributables under dist\: portable staging folder,
    portable .zip and the Inno Setup installer.

.DESCRIPTION
    Encodes the "clean release" payload rules in ONE place, so nothing gets
    forgotten or leaked when staging by hand:

      Ships  : PadsWay.exe, factory data\ (pad_layouts.json, state_map.json,
               known_controllers.json, strings\, virtualpad.json defaults, the factory
               controllers.json pairings, touch_zone_templates.json),
               images\, and the docs (README / MACROS / QUICK_START, docs\ with the
               manual and the technical reference, LICENSE).
      Never  : profiles\, macros.json,
               pad_layouts.json.bak, controller templates, bots\, or the developer's
               own portable.txt.

    The portable zip gets an EMPTY portable.txt of its own, written straight into
    the archive (never into the staging folder, which the installer also packs):
    an unzipped copy keeps its data next to the exe, an installed one under
    %LOCALAPPDATA%\PadsWay (see PadsWay\Paths.h).

    It does NOT compile the C++ app. Build the Release config in Visual Studio
    first; this script only packages the existing x64\Release\PadsWay.exe.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File installer\package.ps1
    powershell -ExecutionPolicy Bypass -File installer\package.ps1 -Version 0.19
    powershell -ExecutionPolicy Bypass -File installer\package.ps1 -SkipZip
#>
[CmdletBinding()]
param(
    [string]$Version = '0.18',
    [string]$Iscc    = 'C:\Programas\Inno Setup 7\ISCC.exe',
    [switch]$SkipZip,
    [switch]$SkipInstaller
)

$ErrorActionPreference = 'Stop'

$root    = Split-Path -Parent $PSScriptRoot          # repo root (script lives in installer\)
$srcData = Join-Path $root 'PadsWay\data'
$srcImg  = Join-Path $root 'PadsWay\images'
$exe     = Join-Path $root 'x64\Release\PadsWay.exe'
$distDir = Join-Path $root 'dist'
$topName = "PadsWay-v$Version-win64"
$stage   = Join-Path $distDir $topName

# --- 1. The freshly built Release exe must exist (we do not compile here) ------
if (-not (Test-Path $exe)) {
    throw "Release exe not found at $exe. Build the Release config in Visual Studio first."
}
Write-Host "Using exe: $exe  ($((Get-Item $exe).LastWriteTime))" -ForegroundColor Cyan

# --- 2. Clean + recreate the staging folder -----------------------------------
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Path (Join-Path $stage 'data') -Force | Out-Null

# --- 3. Executable ------------------------------------------------------------
Copy-Item $exe (Join-Path $stage 'PadsWay.exe')

# --- 4. Docs + LICENSE --------------------------------------------------------
foreach ($doc in 'README.md','README.es.md','QUICK_START.md','QUICK_START.es.md','LICENSE') {
    Copy-Item (Join-Path $root $doc) (Join-Path $stage $doc)
}
# User manual, technical reference and macro syntax (plus their images): the README links into docs\.
Copy-Item (Join-Path $root 'docs') -Destination $stage -Recurse

# --- 5. Factory data\ (whitelist: only shippable assets + safe defaults) -------
# controllers.json ships as-is: the repo copy holds only the factory pairings, with no personal
# remaps (those live in the Mapper/profiles of each user's own copy).
foreach ($f in 'pad_layouts.json','state_map.json','known_controllers.json','virtualpad.json',
               'controllers.json','touch_zone_templates.json') {
    Copy-Item (Join-Path $srcData $f) (Join-Path $stage "data\$f")
}
Copy-Item (Join-Path $srcData 'strings') -Destination (Join-Path $stage 'data') -Recurse
# The repo's virtualpad.json is the developer's own working copy, so the shipped one gets
# end-user defaults: no live log console window, English UI (the most international
# default; QUICK_START explains how to switch to Spanish) and the Xbox 360 virtual pad.
# Text replace instead of ConvertFrom/ConvertTo-Json: PS 5.1 would reformat the whole file.
# Each key must exist, so a renamed key fails the build instead of shipping dev values.
$vpJson = Join-Path $stage 'data\virtualpad.json'
$vpText = [System.IO.File]::ReadAllText($vpJson)
$vpDefaults = @(
    @{ Key = 'console'; Pattern = '"console"\s*:\s*(true|false)'; Value = '"console": false' },
    @{ Key = 'locale';  Pattern = '"locale"\s*:\s*"[^"]*"';      Value = '"locale": "en"' },
    @{ Key = 'output_type'; Pattern = '"output_type"\s*:\s*"[^"]*"'; Value = '"output_type": "xbox"' }
)
foreach ($def in $vpDefaults) {
    if ($vpText -notmatch $def.Pattern) {
        throw "virtualpad.json has no ""$($def.Key)"" key; update this step in package.ps1."
    }
    $vpText = $vpText -replace $def.Pattern, $def.Value
}
[System.IO.File]::WriteAllText($vpJson, $vpText, (New-Object System.Text.UTF8Encoding $false))

# --- 6. images\ (drop the Krita originals in founts\) -------------------------
Copy-Item $srcImg -Destination $stage -Recurse
$founts = Join-Path $stage 'images\founts'
if (Test-Path $founts) { Remove-Item $founts -Recurse -Force }

# --- 7. Guard: portable.txt must NEVER reach the staging folder ---------------
# The installer packs this folder, and an installed copy must not run portable (it would try to
# write under Program Files). The zip adds its own empty portable.txt in step 8.
Get-ChildItem $stage -Recurse -Filter 'portable.txt' -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Warning "Removed stray portable.txt from staging: $($_.FullName)"
    Remove-Item $_.FullName -Force
}
Write-Host "Staging ready: $stage" -ForegroundColor Green

# --- 8. Portable .zip ---------------------------------------------------------
# The ZIP standard requires '/' separators. PowerShell 5.1 Compress-Archive and
# ZipFile.CreateFromDirectory both write '\', which other extractors mishandle
# (folder structure lost). So we build the archive by hand, normalising names.
if (-not $SkipZip) {
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = Join-Path $distDir "$topName.zip"
    if (Test-Path $zip) { Remove-Item $zip -Force }
    $archive = [System.IO.Compression.ZipFile]::Open($zip, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        Get-ChildItem $stage -Recurse -File | ForEach-Object {
            $rel = $_.FullName.Substring($stage.Length + 1).Replace([char]92, [char]47)  # backslash -> slash
            [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $_.FullName, "$topName/$rel") | Out-Null
        }
        # Portable marker, zip only: an empty entry, opened and closed so it is written as a file.
        $archive.CreateEntry("$topName/portable.txt").Open().Dispose()
    } finally {
        $archive.Dispose()
    }
    # Verify no backslash leaked into entry names, and that the portable marker is there.
    $reader = [System.IO.Compression.ZipFile]::OpenRead($zip)
    try {
        $bad      = @($reader.Entries | Where-Object { $_.FullName -match '\\' })
        $portable = @($reader.Entries | Where-Object { $_.FullName -eq "$topName/portable.txt" })
    } finally { $reader.Dispose() }
    if ($bad.Count -gt 0) { throw "Zip has $($bad.Count) backslash entries (broken structure)." }
    if ($portable.Count -ne 1) { throw "Zip is missing $topName/portable.txt." }
    Write-Host "Portable zip: $zip" -ForegroundColor Green
}

# --- 9. Installer via Inno Setup ----------------------------------------------
# The setup bundles the ViGEmBus and HidHide installers (see PadsWay.iss). They are
# kept in installer\redist\ (gitignored: 14 MB of third-party binaries) and that folder
# is never cleaned, so it doubles as our own copy if the upstream releases ever vanish.
# A file is downloaded only when missing; its SHA-256 is ALWAYS checked, so a corrupt
# or tampered binary can never be packaged. Bumping a version means updating the name,
# URL and hash here AND the file name in PadsWay.iss.
$redist  = Join-Path $PSScriptRoot 'redist'
$drivers = @(
    @{ File = 'ViGEmBus_1.22.0_x64_x86_arm64.exe'
       Url  = 'https://github.com/nefarius/ViGEmBus/releases/download/v1.22.0/ViGEmBus_1.22.0_x64_x86_arm64.exe'
       Sha  = '89220A7865076B342892F98865F3499FB7C4CFD673159E89D352C360FD014C6A' },
    @{ File = 'HidHide_1.5.230_x64.exe'
       Url  = 'https://github.com/nefarius/HidHide/releases/download/v1.5.230.0/HidHide_1.5.230_x64.exe'
       Sha  = 'F4BBBCB82E6258641B887C74BC81C4C5F66E4AA811808DFC304347687B7605F6' }
)
if (-not $SkipInstaller) {
    New-Item -ItemType Directory -Path $redist -Force | Out-Null
    foreach ($drv in $drivers) {
        $dest = Join-Path $redist $drv.File
        if (-not (Test-Path $dest)) {
            Write-Host "Downloading $($drv.File) ..." -ForegroundColor Cyan
            # GitHub requires TLS 1.2; PowerShell 5.1 may not enable it by default.
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -Uri $drv.Url -OutFile $dest -UseBasicParsing
        }
        $hash = (Get-FileHash $dest -Algorithm SHA256).Hash
        if ($hash -ne $drv.Sha) {
            throw "SHA-256 mismatch for $dest (got $hash). Delete it to re-download, or check the release."
        }
        Write-Host "Driver OK: $($drv.File)" -ForegroundColor Green
    }
}

if (-not $SkipInstaller) {
    if (-not (Test-Path $Iscc)) {
        throw "ISCC not found at $Iscc. Pass -Iscc PATH or install Inno Setup 7."
    }
    & $Iscc "/DAppVersion=$Version" (Join-Path $root 'installer\PadsWay.iss')
    if ($LASTEXITCODE -ne 0) { throw "ISCC failed with exit code $LASTEXITCODE." }
    Write-Host "Installer: $(Join-Path $distDir ('PadsWay-v' + $Version + '-setup.exe'))" -ForegroundColor Green
}

Write-Host "Done." -ForegroundColor Green
