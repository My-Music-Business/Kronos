# Windows VS2022 Release Pipeline (Local-First)

This project supports a local Windows release packaging flow for:

- Standalone app (`Kronos.exe`)
- VST3 plugin bundle (`Kronos.vst3`)

AU is not built on Windows.

## Current trust model (beta)

Windows code-signing is intentionally disabled for now. Installers and binaries are unsigned, so users may see SmartScreen/Unknown Publisher warnings and choose to continue.

## Prerequisites (Windows machine)

- Visual Studio 2022 with C++ workload
- Inno Setup 5 or 6 (`ISCC.exe`)
  - default lookup paths:
    - `C:\Program Files (x86)\Inno Setup 6\ISCC.exe`
    - `C:\Program Files\Inno Setup 6\ISCC.exe`
    - `C:\Program Files (x86)\Inno Setup 5\ISCC.exe`
    - `C:\Program Files\Inno Setup 5\ISCC.exe`
  - or set `KRONOS_INNO_COMPILER` to custom path

## After pulling changes to embedded resources

`JuceLibraryCode` is not in git, so a Windows machine keeps its own generated `BinaryData.cpp`. When fonts or other resources change, regenerate it before building, then restore the tracked project files, because a Projucer save removes the custom post-build steps:

```powershell
& "<path to Projucer.exe>" --resave Kronos.jucer
git restore Builds/VisualStudio2022/Kronos_SharedCode.vcxproj Builds/VisualStudio2022/Kronos_StandalonePlugin.vcxproj Builds/VisualStudio2022/Kronos_VST3.vcxproj Builds/VisualStudio2022/Kronos_VST3ManifestHelper.vcxproj
```

## IDE auto-packaging behavior

Release post-build hooks are wired in:

- `Builds/VisualStudio2022/Kronos_StandalonePlugin.vcxproj`
- `Builds/VisualStudio2022/Kronos_VST3.vcxproj`

Hook command:

```bat
if /I "$(ProjectName)"=="Kronos_StandalonePlugin" powershell -NoProfile -ExecutionPolicy Bypass -File "$(SolutionDir)..\..\scripts\release\windows-release.ps1" -SolutionDir "$(SolutionDir)..\.." -Configuration "$(Configuration)" -Platform "$(Platform)" -TriggeredByPostBuild
```

This gate ensures packaging runs once per solution build (from Standalone project only).

## Manual command (optional)

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release/windows-release.ps1 `
  -SolutionDir "." -Configuration "Release" -Platform "x64"
```

## One-command release (recommended)

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release/windows-cut-release.ps1 `
  -Version "2.0.0-beta.1"
```

This wrapper:

- validates version format (`x.y.z` or `x.y.z-beta.N`)
- updates project/plugin version metadata to core semver (`2.0.0` in this example)
- builds `Kronos - VST3` and `Kronos - Standalone Plugin` in `Release|x64`
- runs the embedded JUCE test gate (`scripts/run_tests_windows.ps1 -Configuration Release`) using the same in-plugin test suite as macOS
- runs installer packaging and writes checksums

## Output

The Windows acceptance workflow requests 30 days of retention for the installer
and its checksum, replacing the three-day window after Jacob's December 18,
2026 direction. This applies to future uploads after this workflow change is
integrated; it does not extend artifacts already uploaded. Repository retention
limits still apply. See [GitHub's artifact retention documentation](https://github.com/actions/upload-artifact#retention-period).

For the 2.1.0-beta.1 candidate, run `50431016682` produced artifact
`17286591829`, expiring December 21, 2026 at 9:29:22 p.m. Eastern. Codex downloaded
and independently verified the archive and inner installer on December 18,
before expiry. The exact installer SHA-256 is
`bc88f2eb8a43c3e7254091dfe0e2036a81b5ccfe2d8c1a9099475308ee53cdd6`.
Local retention is separate from publication; the release owner records actual
S3 versions and registry changes on MUS-160. No rebuild was required.

- `dist/windows/Kronos-<version>-setup.exe`
- `dist/windows/Kronos-<version>-setup.exe.sha256`

## Installer contents

Installer provides selectable components:

- Standalone application
- VST3 plugin
- User Guide files (rendered from `Kronos_Manual/Kronos Manual/Kronos Manual.md` as canonical source, including `manual_screenshots/` assets)

Installer shows separate destination pages:

- Standalone/User Guide default: `C:\Program Files\Kronos`
- VST3 default: `C:\Program Files\Common Files\VST3`

## Optional environment controls

- `KRONOS_WINDOWS_AUTO_RELEASE=0` disables auto-packaging from build hooks.
- `KRONOS_INNO_COMPILER=<full path to ISCC.exe>` overrides Inno compiler path.

## Manual test command (Windows)

Run the Windows embedded test suite directly:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/run_tests_windows.ps1 -Configuration Release
```

## Update log

- 2026-03-01: Added VS2022 Release auto-packaging pipeline for Standalone + VST3.
- 2026-03-01: Added `windows-cut-release.ps1` one-command Windows release wrapper.
- 2026-03-05: Added mandatory Windows release test gate and fail-on-test-failure behavior.
- 2026-03-05: Added rendered/bundled user guide assets from `Kronos_Manual/Kronos Manual/Kronos Manual.md`.

## Activation setup preview

When the Standalone component is selected, Inno Setup offers an optional
**Open Kronos to enter a licence key** checkbox at the end of interactive
installation. It launches Kronos as the original desktop user with
`--activate`. Silent installs skip the launch. Selecting **Not now** leaves
local tracking available, and **Activate official copy** remains in the menu.
This preview does not submit keys to a production server.
