[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $Bundle,
    [Parameter(Mandatory)][string] $JuceSource,
    [Parameter(Mandatory)][string] $OutputDirectory,
    [string] $ReleaseTag
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$bundlePath = (Resolve-Path -LiteralPath $Bundle).Path
$jucePath = (Resolve-Path -LiteralPath $JuceSource).Path
$cmake = Get-Content -LiteralPath (Join-Path $root 'CMakeLists.txt') -Raw
if ($cmake -notmatch '(?m)^project\(DisDorktion VERSION (\d+\.\d+\.\d+)\b') {
    throw 'Could not read the DisDorktion version from CMakeLists.txt.'
}
$version = $Matches[1]
if ($ReleaseTag -and $ReleaseTag -cne "v$version") {
    throw "Release tag $ReleaseTag does not match project version $version."
}

$binary = 'Contents/x86_64-win/DisDorktion.vst3'
$manifest = 'Contents/Resources/moduleinfo.json'
foreach ($relative in @($binary, $manifest)) {
    if (!(Test-Path -LiteralPath (Join-Path $bundlePath $relative) -PathType Leaf)) {
        throw "Incomplete VST3 bundle. Missing $relative."
    }
}
# JUCE's manifest generator writes trailing commas.
$metadata = (Get-Content -LiteralPath (Join-Path $bundlePath $manifest) -Raw) -replace ',(?=\s*[}\]])', '' |
    ConvertFrom-Json
if ($metadata.Name -cne 'DisDorktion' -or $metadata.Version -cne $version) {
    throw "The supplied VST3 is not DisDorktion version $version."
}
if ($metadata.'Factory Info'.Vendor -cne 'LordZordack') {
    throw 'The supplied DisDorktion VST3 does not report LordZordack as its vendor. Rebuild the Release bundle before packaging.'
}

$lock = Get-Content -LiteralPath (Join-Path $root 'cmake/tools-lock.json') -Raw | ConvertFrom-Json
$tools = Join-Path $root 'build/installer-tools'
$archive = Join-Path $tools "nsis-$($lock.nsis.version).zip"
$nsis = Join-Path $tools "nsis-$($lock.nsis.version)"
New-Item -ItemType Directory -Path $tools -Force | Out-Null
if (!(Test-Path -LiteralPath $archive) -or (Get-FileHash -LiteralPath $archive).Hash -ne $lock.nsis.sha256) {
    & curl.exe --fail --location --retry 3 --output $archive $lock.nsis.url
    if ($LASTEXITCODE -ne 0 -or (Get-FileHash -LiteralPath $archive).Hash -ne $lock.nsis.sha256) {
        throw 'The downloaded NSIS archive did not match the pinned tool.'
    }
}
Expand-Archive -LiteralPath $archive -DestinationPath $tools -Force

$output = (New-Item -ItemType Directory -Path $OutputDirectory -Force).FullName
$filename = 'DisDorktion-Windows-x64-Setup.exe'
$working = Join-Path $tools ('packaging-' + [guid]::NewGuid().ToString('N'))
$payload = Join-Path $working 'payload'
$licenses = Join-Path $payload 'Contents/Resources/DisDorktion-Licenses'
New-Item -ItemType Directory -Path $licenses -Force | Out-Null
try {
    foreach ($relative in @($binary, $manifest)) {
        $destination = Join-Path $payload $relative
        New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $bundlePath $relative) -Destination $destination
    }
    Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination (Join-Path $licenses 'AGPL-3.0.txt')
    Copy-Item -LiteralPath (Join-Path $root 'THIRD_PARTY_NOTICES.md') -Destination $licenses
    Copy-Item -LiteralPath (Join-Path $nsis 'COPYING') -Destination (Join-Path $licenses 'NSIS.txt')
    $juceNotices = [ordered]@{
        'JUCE.md' = 'LICENSE.md'
        'VST3-SDK.txt' = 'modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt'
        'FLAC.txt' = 'modules/juce_audio_formats/codecs/flac/Flac Licence.txt'
        'Ogg-Vorbis.txt' = 'modules/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt'
        'JPEG.txt' = 'modules/juce_graphics/image_formats/jpglib/README'
        'libpng.txt' = 'modules/juce_graphics/image_formats/pnglib/LICENSE'
        'zlib.txt' = 'modules/juce_core/zip/zlib/LICENSE'
        'HarfBuzz.txt' = 'modules/juce_graphics/fonts/harfbuzz/COPYING'
        'SheenBidi.txt' = 'modules/juce_graphics/unicode/sheenbidi/LICENSE'
    }
    foreach ($entry in $juceNotices.GetEnumerator()) {
        Copy-Item -LiteralPath (Join-Path $jucePath $entry.Value) -Destination (Join-Path $licenses $entry.Key)
    }

    $installer = Join-Path $working $filename
    $compilerArgs = @('/V3', "/DVERSION=$version", "/DPAYLOAD=$payload", "/DOUTPUT=$installer",
        (Join-Path $PSScriptRoot 'DisDorktion.nsi'))
    & (Join-Path $nsis 'makensis.exe') @compilerArgs
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $installer -PathType Leaf)) {
        throw 'NSIS could not build the installer.'
    }
    Copy-Item -LiteralPath $installer -Destination (Join-Path $output $filename) -Force
    $checksum = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash.ToLowerInvariant()
    "$checksum  $filename" | Set-Content -LiteralPath (Join-Path $output "$filename.sha256") -Encoding ascii
} finally {
    $resolvedWorking = (Resolve-Path -LiteralPath $working).Path
    $resolvedTools = (Resolve-Path -LiteralPath $tools).Path
    if ((Split-Path -Parent $resolvedWorking) -eq $resolvedTools) {
        Remove-Item -LiteralPath $resolvedWorking -Recurse -Force
    }
}
