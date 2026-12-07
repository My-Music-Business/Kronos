# Contributing to Kronos

Kronos tracks time in DAW projects. Fixes, host compatibility reports, documentation improvements, and focused tests are welcome.

## Build and test

Use a checkout separate from any installed copy of Kronos. Install Git LFS, then run `git lfs pull` after cloning so the manual screenshots are available. Use [JUCE and Projucer 7.0.12](https://github.com/juce-framework/JUCE/releases/tag/7.0.12), with Xcode on macOS or Visual Studio 2022 and the Desktop development with C++ workload on Windows.

1. Open `Kronos.jucer` and point the JUCE module paths at your JUCE installation. Save to generate the project for your platform.
2. Start with the standalone target. For AU or VST3 testing, work in an isolated checkout and disable the exporter's post-build plugin copy before building. Build the target you need and choose explicitly which bundle your test host loads.
3. Run the embedded tests from the repository root.

On macOS:

```bash
./scripts/run_tests_macos.sh Debug
```

On Windows, from Developer PowerShell for VS2022:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/run_tests_windows.ps1 -Configuration Release
```

If you change session tracking or restore behavior, try a fresh project, reopening a saved project, and restoring a small test backup. Include the OS, format and DAW version for any host check you report. Maintainer packaging instructions are in [macOS releases](docs/release-macos.md) and [Windows releases](docs/release-windows.md).

## Report a bug or propose a change

Search [issues](https://github.com/My-Music-Business/Kronos/issues) first. For a bug, include the Kronos version or commit, OS, DAW and format, steps to reproduce, and what you expected to happen. Use a minimal project or fictional tracking data. Review logs and screenshots before posting so you don’t share private project names, paths or account data.

For a feature request, describe the session workflow you want to improve. Screenshots and examples help explain UI changes.

## Open a pull request

Fork the repository, branch from `main`, and keep the change focused. Explain what changed, why, and the test commands and results. For changes visible to users, update the [user guide](Kronos_Manual/Kronos%20Manual/Kronos%20Manual.md) and include a screenshot when it helps review. Build outputs, installers and personal IDE settings belong outside the pull request.

Use code and assets you have the right to contribute and preserve existing credits and licence notices. Include the source and licence for any new third-party dependency. Kronos is [GPL-3.0-or-later](LICENSE) and includes the [full GPLv3 text](COPYING).
