param(
    [Parameter(Mandatory)][string]$Installer,
    [Parameter(Mandatory)][string]$JuceRoot,
    [Parameter(Mandatory)][string]$OutputRoot
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$installerPath = (Resolve-Path $Installer).Path
$juce = (Resolve-Path $JuceRoot).Path
if (Test-Path -LiteralPath $OutputRoot) { throw 'The release pair needs a new output directory.' }

$commit = (& git -C $repo rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $commit -cnotmatch '^[a-f0-9]{40}$') { throw 'Missing exact build commit.' }
$files = @(& git -C $repo -c core.quotepath=false ls-files -- 'Source' 'Resources' 'scripts' 'Builds/VisualStudio2022' 'output/pdf' '.github/workflows/windows-acceptance.yml' 'docs/release-windows.md' 'Kronos.jucer' 'LICENSE' 'COPYING')
if ($LASTEXITCODE -ne 0 -or $files.Count -lt 30) { throw 'Incomplete tracked build inputs.' }

$stage = Join-Path $OutputRoot 'source'
New-Item -Path $stage -ItemType Directory | Out-Null
foreach ($file in $files) {
    $from = Join-Path $repo $file
    if (-not (Test-Path -LiteralPath $from -PathType Leaf)) { throw "Missing source: $file" }
    if ((Get-Item -LiteralPath $from).Length -lt 1024 -and
        (Get-Content -LiteralPath $from -TotalCount 1) -ceq 'version https://git-lfs.github.com/spec/v1') {
        throw "Missing Git LFS body: $file"
    }
    $to = Join-Path $stage $file
    New-Item -Path (Split-Path -Parent $to) -ItemType Directory -Force | Out-Null
    Copy-Item -LiteralPath $from -Destination $to
}

$generated = Join-Path $repo 'JuceLibraryCode'
if (-not (Test-Path -LiteralPath (Join-Path $generated 'BinaryData.cpp') -PathType Leaf)) {
    throw 'Generated build inputs were not retained.'
}
Copy-Item -LiteralPath $generated -Destination (Join-Path $stage 'JuceLibraryCode') -Recurse
$vendor = Join-Path $stage 'third-party/JUCE-7.0.12'
New-Item -Path $vendor -ItemType Directory | Out-Null
foreach ($item in @('modules', 'LICENSE.md')) {
    Copy-Item -LiteralPath (Join-Path $juce $item) -Destination $vendor -Recurse
}
@"
Kronos Windows beta corresponding source
Build commit: $commit

See COPYING for GPL version 3 and LICENSE for the Kronos copyright and
GPL-3.0-or-later notice. JUCE and font notices are in third-party/JUCE-7.0.12
and Resources/fonts. The existing nonbinding redistribution request does not
change the rights granted by the GPL.

The included generated resources were used for this build. Set
KRONOS_JUCE_MODULES to third-party/JUCE-7.0.12/modules, add Visual Studio 2022
MSBuild to PATH, and run scripts/release/windows-cut-release.ps1 for version
2.0.0 and platform x64 from this archive. Prerequisites are listed in
docs/release-windows.md. No account, expiry, or activation is needed.
"@ | Set-Content -LiteralPath (Join-Path $stage 'SOURCE-READ-ME.txt') -Encoding utf8

$installerCopy = Join-Path $OutputRoot 'Kronos-Windows-x64-setup.exe'
$archive = Join-Path $OutputRoot 'Kronos-Windows-x64-corresponding-source.zip'
Copy-Item -LiteralPath $installerPath -Destination $installerCopy
& tar.exe -a -c -f $archive -C $stage .
if ($LASTEXITCODE -ne 0) { throw 'Corresponding source archive failed.' }
$contents = @(& tar.exe -tf $archive | ForEach-Object { $_ -replace '^\./', '' })
if ($LASTEXITCODE -ne 0) { throw 'Could not read back the archive.' }
foreach ($required in @('COPYING','LICENSE','Kronos.jucer','JuceLibraryCode/BinaryData.cpp',
        'Source/PluginProcessor.cpp','Resources/fonts/SourceSans3-OFL.txt',
        'third-party/JUCE-7.0.12/LICENSE.md','scripts/release/windows-cut-release.ps1','SOURCE-READ-ME.txt')) {
    if ($contents -cnotcontains $required) { throw "Archive missing $required" }
}
[ordered]@{
    platform = 'windows'
    commit = $commit
    installerSha256 = (Get-FileHash -LiteralPath $installerCopy).Hash.ToLowerInvariant()
    sourceSha256 = (Get-FileHash -LiteralPath $archive).Hash.ToLowerInvariant()
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $OutputRoot 'kronos-windows-beta.json') -Encoding utf8
