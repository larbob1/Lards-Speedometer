# Build from an extracted project source tree, not from an installed game.
# Requires PowerShell 7, CMake and Visual Studio 2022 or later with x64 C++ tools.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SdkArchive,
    [Parameter(Mandatory)][string]$WorkDirectory,
    [switch]$MinimalBundle
)
$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw 'This build recipe requires a Windows x64 build environment.' }
$source = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$archive = (Resolve-Path -LiteralPath $SdkArchive).Path
$work = [IO.Path]::GetFullPath($WorkDirectory)
if (Test-Path -LiteralPath $work) { throw 'Use a new, nonexistent work directory outside the game installation.' }
if (!(Test-Path -LiteralPath (Join-Path $source 'CMakeLists.txt') -PathType Leaf)) {
    throw 'Run the script from the extracted project source tree.'
}
if ($MinimalBundle) {
    # Validate each member before extraction. Only reviewed paths are written.
    $review = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'modsdk-build-inputs.json') -Raw | ConvertFrom-Json
    if ($review.schema -ne 1 -or $review.sdk -cne '1.6.0-beta.1' -or $review.files.Count -ne 12) {
        throw 'Invalid reviewed dependency manifest.'
    }
    $sdk = Join-Path $work 'sdk/modsdk-build-inputs'
    $zip = [IO.Compression.ZipFile]::OpenRead($archive)
    try {
        $files = @($zip.Entries | Where-Object { !$_.FullName.EndsWith('/') })
        if ($files.Count -ne $review.files.Count) { throw 'Unexpected bundle file count.' }
        foreach ($item in $review.files) {
            if ($item.path -notmatch '^[a-zA-Z0-9_.-]+(?:/[a-zA-Z0-9_.-]+)*$' -or
                ($item.path.Split('/') | Where-Object { $_ -in '.', '..' })) { throw 'Unsafe manifest path.' }
            $name = 'modsdk-build-inputs/' + $item.path
            $entry = @($files | Where-Object FullName -CEQ $name)
            if ($entry.Count -ne 1 -or $entry[0].Length -ne $item.bytes) { throw "Unexpected bundle member: $name" }
            $stream = $entry[0].Open()
            try {
                $hash = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($stream)).ToLowerInvariant()
                if ($hash -cne $item.sha256) { throw "Dependency checksum mismatch: $name" }
            } finally { $stream.Dispose() }
        }
        New-Item -ItemType Directory -Path $sdk -Force | Out-Null
        foreach ($item in $review.files) {
            $entry = $zip.GetEntry('modsdk-build-inputs/' + $item.path)
            $target = Join-Path $sdk $item.path
            New-Item -ItemType Directory -Force (Split-Path -Parent $target) | Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $false)
            if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant() -cne $item.sha256) {
                throw "Extracted dependency checksum mismatch: $($item.path)"
            }
        }
    } finally { $zip.Dispose() }
} else {
    $expected = '092d563f89aca1d01b6f97cc59331467a46e577962ac125edb9b5777c2748d4a'
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -cne $expected) {
        throw 'SDK archive SHA256 does not match the pinned release.'
    }
    New-Item -ItemType Directory -Path $work | Out-Null
    $copy = Join-Path $work 'modsdk-sdk.zip'
    Copy-Item -LiteralPath $archive -Destination $copy
    if ((Get-FileHash -LiteralPath $copy -Algorithm SHA256).Hash.ToLowerInvariant() -cne $expected) {
        throw 'Copied SDK archive SHA256 mismatch.'
    }
    Expand-Archive -LiteralPath $copy -DestinationPath (Join-Path $work 'sdk')
    $sdk = Join-Path $work 'sdk/modsdk-1.6.0-sdk'
}
$cmakeDir = Join-Path $sdk 'lib/cmake/modsdk'
$includeDir = Join-Path $sdk 'include'
if (!(Test-Path -LiteralPath "$includeDir/modsdk/modsdk.h" -PathType Leaf) -or
    !(Test-Path -LiteralPath "$sdk/lib/imgui.lib" -PathType Leaf) -or
    !(Test-Path -LiteralPath $cmakeDir -PathType Container)) {
    throw 'Pinned SDK layout not found.'
}
$build = Join-Path $work 'build'
cmake -S $source -B $build -A x64 -DSPEEDO_BUILD_MOD=ON -DSPEEDO_BUILD_DESIGNER=OFF -DBUILD_TESTING=OFF "-Dmodsdk_DIR=$cmakeDir" "-DSPEEDO_MODSDK_INCLUDE_DIR=$includeDir"
if ($LASTEXITCODE -ne 0) { throw 'Configure failed.' }
cmake --build $build --config Release --target lards_speedo speedo_modsdk_adapter_tests
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
& "$build/Release/speedo_modsdk_adapter_tests.exe"
if ($LASTEXITCODE -ne 0) { throw 'SDK adapter tests failed.' }
$dll = Get-Item -LiteralPath "$build/out/mods/lards-speedo/LardsSpeedo.dll"
Write-Host "Compiled and tested DLL: $($dll.FullName)"
Get-FileHash -LiteralPath $dll.FullName -Algorithm SHA256
Write-Host 'Build only. No game files were accessed or mod installed; gameplay acceptance remains required.'
