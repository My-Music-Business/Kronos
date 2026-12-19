param([string]$DependencyDirectory = 'build/licensing-deps')
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
$deps = [IO.Path]::GetFullPath((Join-Path $repo $DependencyDirectory))
$downloads = Join-Path $deps 'downloads'
New-Item -ItemType Directory -Force -Path $downloads | Out-Null
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$ProgressPreference = 'SilentlyContinue'
function Get-VerifiedDownload([string]$Url, [string]$Path, [string]$Algorithm, [string]$Expected) {
    if (!(Test-Path -LiteralPath $Path)) { Invoke-WebRequest -UseBasicParsing -TimeoutSec 300 $Url -OutFile $Path }
    if ((Get-FileHash -LiteralPath $Path -Algorithm $Algorithm).Hash.ToLowerInvariant() -ne $Expected) { throw "Checksum mismatch: $Path" }
}
Get-VerifiedDownload 'https://github.com/openssl/openssl/releases/download/openssl-3.5.9/openssl-3.5.9.tar.gz' "$downloads\openssl-3.5.9.tar.gz" SHA256 '603f5602e2eef00d77fbd429d34dcd5822bb301757a1bc9cdb24c670f1eb859a'
# Portable build tool only; no Perl components are distributed with Kronos.
Get-VerifiedDownload 'https://strawberryperl.com/download/5.32.1.1/strawberry-perl-5.32.1.1-32bit.zip' "$downloads\strawberry-perl.zip" SHA512 '936381254fea2e596db6a16c23b08ced25c4081fda484e1b8c4356755016e4b956bd00f3d2ee651d5f41a7695e9998f6c1ac3f4a237212b9c55aca8c5fea14e9'
if (!(Test-Path "$deps\openssl-3.5.9\Configure")) {
    tar -xzf "$downloads\openssl-3.5.9.tar.gz" -C $deps
    if ($LASTEXITCODE -ne 0) { throw 'OpenSSL source extraction failed.' }
}
if (!(Test-Path "$deps\perl\perl\bin\perl.exe")) {
    New-Item -ItemType Directory -Force "$deps\perl" | Out-Null
    tar -xf "$downloads\strawberry-perl.zip" -C "$deps\perl" perl
    if ($LASTEXITCODE -ne 0) { throw 'Perl extraction failed.' }
}
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Visual Studio C++ x64 tools not found.' }
$prefix = "$deps\openssl-static"
# Pure C crypto is sufficient for small Ed25519 licence checks and avoids a NASM dependency.
$commands = @"
@echo off
call "$vs\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
set "PATH=$deps\perl\perl\bin;%PATH%"
set LC_ALL=C
set LC_CTYPE=C
set LANG=C
cd /d "$deps\openssl-3.5.9"
perl Configure VC-WIN64A no-shared no-asm no-module no-tests --prefix="$prefix" --libdir=lib
if errorlevel 1 exit /b 1
nmake /nologo build_libs > "$deps\openssl-build.log" 2>&1
if errorlevel 1 exit /b 1
nmake /nologo install_dev > "$deps\openssl-install.log" 2>&1
if errorlevel 1 exit /b 1
copy /y LICENSE.txt "$prefix\LICENSE.txt"
"@
[IO.File]::WriteAllText("$deps\build-crypto.cmd",$commands)
& "$deps\build-crypto.cmd"
if ($LASTEXITCODE -ne 0) { throw "OpenSSL build failed. See $deps\openssl-build.log and openssl-install.log" }
Write-Output "Static OpenSSL 3.5.9 x64 /MT: $prefix"
