# Build, test, stage, ZIP and install ACNA MODULAR for Windows x64.
# Usage: powershell -ExecutionPolicy Bypass -File scripts\package.ps1

param(
    [switch]$SkipBuild,
    [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'
$root      = Split-Path -Parent $PSScriptRoot
$build     = Join-Path $root 'build'
$dist      = Join-Path $root 'dist'
$stage     = Join-Path $build 'package'
$version   = '0.5.0'
$product   = 'ACNA MODULAR'
$vst3Name  = 'ACNA MODULAR.vst3'
$productFx = 'ACNA MODULAR FX'
$vst3Fx    = 'ACNA MODULAR FX.vst3'

function Step($text) { Write-Host "`n== $text ==" -ForegroundColor Cyan }

if (-not $SkipBuild) {
    Step 'Configure'
    cmake -S $root -B $build -G "Visual Studio 17 2022" -A x64
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }

    Step 'Build Release'
    cmake --build $build --config Release --parallel 8
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
}

if (-not $SkipTests) {
    Step 'Tests'
    & (Join-Path $build 'ACNA_MODULAR_TESTS_artefacts\Release\ACNA_MODULAR_TESTS.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Engine tests failed' }
}

$release    = Join-Path $build 'ACNA_MODULAR_artefacts\Release'
$standalone = Join-Path $release "Standalone\$product.exe"
$vst3       = Join-Path $release "VST3\$vst3Name"

$fxRelease    = Join-Path $build 'ACNA_MODULAR_FX_artefacts\Release'
$fxStandalone = Join-Path $fxRelease "Standalone\$productFx.exe"
$fxVst3       = Join-Path $fxRelease "VST3\$vst3Fx"

if (-not (Test-Path $standalone))   { throw "Standalone not found: $standalone" }
if (-not (Test-Path $vst3))         { throw "VST3 bundle not found: $vst3" }
if (-not (Test-Path $fxStandalone)) { throw "FX standalone not found: $fxStandalone" }
if (-not (Test-Path $fxVst3))       { throw "FX VST3 bundle not found: $fxVst3" }

Step 'Stage package'
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force -Path $stage, (Join-Path $stage 'Documentation'), (Join-Path $stage 'VST3') | Out-Null
Copy-Item $standalone (Join-Path $stage "$product.exe")
Copy-Item $fxStandalone (Join-Path $stage "$productFx.exe")
Copy-Item -Recurse $vst3 (Join-Path $stage "VST3\$vst3Name")
Copy-Item -Recurse $fxVst3 (Join-Path $stage "VST3\$vst3Fx")
Copy-Item (Join-Path $root 'README.md') (Join-Path $stage 'Documentation\README.md')
Get-ChildItem (Join-Path $root 'docs') -File |
    Where-Object { $_.Extension -in '.md', '.docx' } |
    Copy-Item -Destination (Join-Path $stage 'Documentation')

$install = @"
$product $version - Windows x64
================================

Two builds share the same node graph engine:
  ACNA MODULAR      instrument (VST3 + standalone)
  ACNA MODULAR FX   effect processor (VST3 + standalone, audio input)

Standalone
  Run either "ACNA MODULAR.exe" or "ACNA MODULAR FX.exe".

VST3 plug-ins
  Copy both "VST3\$vst3Name" and "VST3\$vst3Fx" to:
    C:\Program Files\Common Files\VST3\
  Then rescan plug-ins in your DAW.

Recommended
  Use the installer (ACNA_MODULAR_${version}_Setup.exe). It writes both VST3s to
  the shared VST3 folder, creates shortcuts and registers an uninstaller.

Documentation
  See the Documentation folder for the user manual, module reference and UI guide.

(c) 2026 ACNA Audio. The installer is unsigned; Windows SmartScreen may warn.
"@
$install | Set-Content -LiteralPath (Join-Path $stage 'INSTALL.txt') -Encoding UTF8

Step 'Portable ZIP'
New-Item -ItemType Directory -Force -Path $dist | Out-Null
$zip = Join-Path $dist "ACNA_MODULAR_${version}_Windows_x64.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -CompressionLevel Optimal
Write-Host "  $zip"

Step 'Installer'
$makensis = (Get-Command makensis -ErrorAction SilentlyContinue).Source
if (-not $makensis) {
    $candidate = "${env:ProgramFiles(x86)}\NSIS\makensis.exe"
    if (Test-Path $candidate) { $makensis = $candidate }
}
if (-not $makensis) { throw 'NSIS (makensis.exe) not found. Install NSIS or use the portable ZIP.' }
Push-Location (Join-Path $root 'installer')
try {
    & $makensis 'installer.nsi'
    if ($LASTEXITCODE -ne 0) { throw 'NSIS build failed' }
} finally {
    Pop-Location
}

Step 'Loose binaries'
Copy-Item $standalone (Join-Path $dist "$product.exe") -Force
Copy-Item $fxStandalone (Join-Path $dist "$productFx.exe") -Force
if (Test-Path (Join-Path $dist $vst3Name)) { Remove-Item -Recurse -Force (Join-Path $dist $vst3Name) }
if (Test-Path (Join-Path $dist $vst3Fx)) { Remove-Item -Recurse -Force (Join-Path $dist $vst3Fx) }
Copy-Item -Recurse $vst3 (Join-Path $dist $vst3Name)
Copy-Item -Recurse $fxVst3 (Join-Path $dist $vst3Fx)

Step 'Checksums'
Get-ChildItem $dist -File | Where-Object { $_.Extension -in '.exe', '.zip' } |
    ForEach-Object { "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $_.Name } |
    Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Encoding ASCII

Step 'Done'
Get-ChildItem $dist -File | Select-Object Name, @{n = 'MB'; e = { [math]::Round($_.Length / 1MB, 2) } } |
    Format-Table -AutoSize
