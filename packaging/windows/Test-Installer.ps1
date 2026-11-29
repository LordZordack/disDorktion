param(
    [Parameter(Mandatory)][string] $Installer,
    [Parameter(Mandatory)][string] $Bundle
)

$ErrorActionPreference = 'Stop'
$installerPath = (Resolve-Path -LiteralPath $Installer).Path
$target = Join-Path $env:CommonProgramW6432 'VST3/DisDorktion.vst3'
$binary = 'Contents/x86_64-win/DisDorktion.vst3'
$manifest = 'Contents/Resources/moduleinfo.json'
$presets = Join-Path $env:APPDATA 'DisDorktion/Presets'
$uninstallKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\DisDorktionVST3'
if ((Test-Path -LiteralPath $target) -or (Test-Path -LiteralPath $uninstallKey)) {
    throw 'Installer verification requires a clean Windows test machine.'
}

Add-Type @'
using System;
using System.Runtime.InteropServices;

public static class InstallerTestVst3
{
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
    public static extern IntPtr LoadLibraryW(string path);

    [DllImport("kernel32.dll", CharSet = CharSet.Ansi, ExactSpelling = true, SetLastError = true)]
    public static extern IntPtr GetProcAddress(IntPtr module, string name);

    [DllImport("kernel32.dll")]
    public static extern bool FreeLibrary(IntPtr module);
}
'@

function Invoke-Setup($path, $expectedExit = 0, $arguments = '/S') {
    $process = Start-Process -FilePath $path -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -ne $expectedExit) {
        throw "Expected exit $expectedExit from $path, got $($process.ExitCode)."
    }
}

function Invoke-Uninstaller($expectedExit = 0) {
    # NSIS normally relaunches from a temporary directory. Do that explicitly
    # so the test can wait for the process that returns the uninstall result.
    $copy = Join-Path $env:TEMP ("disdorktion-uninstall-" + [guid]::NewGuid() + ".exe")
    Copy-Item -LiteralPath (Join-Path $target 'Uninstall.exe') -Destination $copy
    try {
        Invoke-Setup $copy $expectedExit "/S _?=$target"
    } finally {
        Remove-Item -LiteralPath $copy
    }
}

function Assert-InstalledFiles {
    foreach ($relative in @($binary, $manifest)) {
        $expected = (Get-FileHash -LiteralPath (Join-Path $Bundle $relative)).Hash
        $actual = (Get-FileHash -LiteralPath (Join-Path $target $relative)).Hash
        if ($actual -ne $expected) { throw "Installed file differs from the build: $relative" }
    }
    $license = Join-Path $target 'Contents/Resources/DisDorktion-Licenses/AGPL-3.0.txt'
    if (!(Test-Path -LiteralPath $license -PathType Leaf)) { throw 'Installed license is missing.' }
    $uninstall = Get-ItemProperty -LiteralPath $uninstallKey
    if ($uninstall.UninstallString -ne ('"' + (Join-Path $target 'Uninstall.exe') + '"')) {
        throw 'Windows uninstall entry does not point to the installed uninstaller.'
    }
}

Invoke-Setup $installerPath
Assert-InstalledFiles
New-Item -ItemType Directory -Path $presets -Force | Out-Null
$preset = Join-Path $presets ("installer-test-" + [guid]::NewGuid() + ".disdorktionpreset")
'Preserve this preset.' | Set-Content -LiteralPath $preset
try {
    $oldBundleMarker = Join-Path $target 'upgrade-test.txt'
    'Prior bundle contents.' | Set-Content -LiteralPath $oldBundleMarker
    $loadedPlugin = [InstallerTestVst3]::LoadLibraryW((Join-Path $target $binary))
    if ($loadedPlugin -eq [IntPtr]::Zero) {
        throw [ComponentModel.Win32Exception]::new([Runtime.InteropServices.Marshal]::GetLastWin32Error())
    }
    try {
        if ([InstallerTestVst3]::GetProcAddress($loadedPlugin, 'GetPluginFactory') -eq [IntPtr]::Zero) {
            throw 'The installed binary does not export the VST3 factory.'
        }
        Invoke-Setup $installerPath 2
        Assert-InstalledFiles
        Invoke-Uninstaller 2
        Assert-InstalledFiles
        if (!(Test-Path -LiteralPath $oldBundleMarker)) { throw 'A blocked operation replaced the bundle.' }
    } finally {
        [void][InstallerTestVst3]::FreeLibrary($loadedPlugin)
    }
    Invoke-Setup $installerPath
    Assert-InstalledFiles
    if (Test-Path -LiteralPath $oldBundleMarker) { throw 'Upgrade did not replace the previous bundle.' }
    if (!(Test-Path -LiteralPath $preset)) { throw 'Upgrade removed a user preset.' }
    Invoke-Uninstaller
    if ((Test-Path -LiteralPath $target) -or (Test-Path -LiteralPath $uninstallKey)) {
        throw 'Uninstall left the VST3 or its Windows uninstall entry.'
    }
    if (!(Test-Path -LiteralPath $preset)) { throw 'Uninstall removed a user preset.' }
} finally {
    Remove-Item -LiteralPath $preset
}
