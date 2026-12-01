[CmdletBinding()]
param(
    [ValidateSet('WindowsPhone81', 'Windows81', 'UWP', 'All')]
    [string]$Target = 'All',
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [ValidateSet('x86', 'x64', 'ARM')]
    [string]$Architecture,
    [string]$MSBuildPath
)

$ErrorActionPreference = 'Stop'
if (-not $MSBuildPath) {
    $MSBuildPath = Join-Path ${env:ProgramFiles(x86)} 'MSBuild\14.0\Bin\MSBuild.exe'
}
if (-not (Test-Path -LiteralPath $MSBuildPath -PathType Leaf)) {
    throw 'MSBuild 14.0 was not found. Install Visual Studio 2015 C++ tools or pass -MSBuildPath.'
}

$targets = if ($Target -eq 'All') { @('WindowsPhone81', 'Windows81', 'UWP') } else { @($Target) }
foreach ($system in $targets) {
    if ($system -eq 'WindowsPhone81' -and $Architecture -eq 'x64') {
        throw 'Windows Phone 8.1 supports ARM devices and the x86 emulator; choose ARM or x86.'
    }
    $solution = Join-Path $PSScriptRoot "TombOfTheMask.$system.sln"
    $architectures = if ($Architecture) { @($Architecture) } elseif ($system -eq 'WindowsPhone81') { @('ARM') }
                     elseif ($system -eq 'Windows81') { @('x86', 'x64', 'ARM') } else { @('x86') }
    foreach ($buildArchitecture in $architectures) {
        Write-Host "Building $system / $buildArchitecture / $Configuration"
        $arguments = @($solution, '/t:Build', "/p:Configuration=$Configuration", "/p:Platform=$buildArchitecture", '/nologo', '/v:minimal')
        if ($system -eq 'UWP' -and $Architecture) { $arguments += '/p:AppxBundle=Never' }
        & $MSBuildPath @arguments
        if ($LASTEXITCODE -ne 0) { throw "Build failed for $system (exit $LASTEXITCODE)." }
        if ($system -eq 'UWP' -and $Architecture) {
            # Switching Always -> Never can leave VS2015's signed test-folder
            # APPX newer than its copy input. Publish the actual build output.
            $nativePlatform = if ($buildArchitecture -eq 'x86') { 'Win32' } else { $buildArchitecture }
            $binaryFolder = Join-Path $PSScriptRoot "Build\UWP\$nativePlatform\$Configuration"
            $builtPackage = Get-ChildItem -LiteralPath $binaryFolder -Filter "TombOfTheMask.UWP_*_$nativePlatform.appx" |
                Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if (-not $builtPackage) { throw "UWP package output missing: $binaryFolder" }
            $publishFolder = Join-Path $PSScriptRoot ("Build\Packages\UWP\$Configuration\" + $builtPackage.BaseName + '_Test')
            New-Item -ItemType Directory -Path $publishFolder -Force | Out-Null
            Copy-Item -LiteralPath $builtPackage.FullName -Destination (Join-Path $publishFolder $builtPackage.Name) -Force
        }
    }
    if ($system -ne 'WindowsPhone81') {
        & (Join-Path $PSScriptRoot 'Signing\SignPackages.ps1') -Target $system
    }
}
Write-Host "New packages: $(Join-Path $PSScriptRoot 'Build\Packages')"
