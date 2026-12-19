# Kronos - DAW Time Tracking Plugin

V2.1.0

**Official release coming March 1st 2025!**

<p align="center">
  <img src="./Kronos_Manual/Kronos%20Manual/manual_screenshots/Kronos%20v2%20Dark.png" alt="Kronos UI">
</p>

Kronos is a simple yet powerful time tracking plugin for your DAW. Keep track of how much time you spend on your music production sessions with an elegant, easy-to-use interface.

## Features

- Real-time session tracking
- Manual and Auto tracking modes, where Auto only counts while you are working in your DAW
- Unlimited session history
- Dark/Light theme support
- Session sorting by date or duration
- Persistent data storage
- Data backup and restoration
- Resizable interface
- Visual time bars for session comparison
- Today, this run, daily average and longest day stats
- Live dial showing the current minute and hour
- Backup restore with a compare step before replacing your log

## Installation

### Supported Formats

- VST3
- AU (Mac only)

### System Requirements

- Windows 10 or later
- macOS 10.13 or later
- A DAW that supports VST3 or AU plugins

## Building from Source

### Prerequisites

- JUCE Framework v8.0.15
- C++20 compatible compiler
- Visual Studio 2022 (Windows) or Xcode (macOS)

### Build Steps

1. Clone the repository:

```bash
git clone https://github.com/jacklion710/kronos.git
```

2. Put JUCE 8.0.15 in a folder named `juce-8.0.15` next to the repository (from the JUCE [releases](https://github.com/juce-framework/JUCE/releases/tag/8.0.15) page), and build its Projucer.

3. Generate the project files: `scripts/regenerate-projects.sh` on macOS, or open `Kronos.jucer` in the Projucer and save.
   The tracked Visual Studio projects find JUCE through `$(KronosJuceModules)` in `Builds/VisualStudio2022/KronosJuce.props`.
4. Build the project in your IDE

## Testing

Kronos now has an embedded JUCE unit test suite for processor/state logic.

### Test Mode

Use these environment variables when launching the standalone target:

- `KRONOS_TEST_MODE=1`: disables auto-start tracking so tests are deterministic.
- `KRONOS_RUN_TESTS=1`: runs the embedded test suite on launch and quits.
- `KRONOS_TEST_RESULTS_FILE=/path/to/file`: writes total failing assertions to the file.

### One-Command Local Test Run (macOS)

From the repo root:

```bash
./scripts/run_tests_macos.sh
```

Optional configuration:

```bash
./scripts/run_tests_macos.sh Release
```

### One-Command Local Test Run (Windows)

From the repo root (Developer PowerShell for VS2022):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/run_tests_windows.ps1 -Configuration Release
```

Release packaging enforces this gate on both platforms:
- `scripts/release/macos-release.sh` fails if `./scripts/run_tests_macos.sh Release` does not pass.
- `scripts/release/windows-release.ps1` fails if `scripts/run_tests_windows.ps1 -Configuration Release` does not pass.
- User guide packaging uses `Kronos_Manual/Kronos Manual/Kronos Manual.md` as the bundled source of truth.

### What the tests currently cover

- State serialization debounce behavior
- New-day session insertion when tracking starts
- Midnight rollover behavior across multiple processor instances
- Debounced state byte reuse (rapid serialization safety)
- Stop-tracking elapsed-time accumulation
- Timer callback per-day and total counter increments
- Legacy/older state restore inserts current day
- Date sorting correctness for `MostTime` mode
- Full state round-trip integrity for params + tracking data
- Invalid/corrupt state payload safety behavior
- Same-day duplicate session-date prevention
- Parameter persistence across serialization boundaries

## Project Structure

- `/Source` - Core plugin implementation
- `/Resources/fonts` - Embedded Source Sans 3 and JetBrains Mono, with their OFL licences
- `/docs/redesign` - The v2 design handoff, spec and screenshots
- `/JuceLibraryCode` - JUCE framework code

## Development

The plugin is built using JUCE framework and follows a standard audio plugin architecture:

- `PluginProcessor` - Handles core functionality and state management
- `PluginEditor` - Manages the UI and user interactions
- `LookAndFeel` - Theme tokens, fonts and shared drawing
- `KronosWidgets` - Path-drawn art, buttons, chamfered panels and the sheet host
- `KronosViews` - Header, dial, readout, sessions list and menu
- `KronosActivity` - Time since the last mouse or keyboard input, from the operating system
- `AboutComponent` - About window with links and information
- `BackupComponent` - Backup window for saving `.kronos` log files with project time data
- `RestoreComponent` - Restore window for loading `.kronos` log files into the project time

## Release Pipeline

Kronos now includes the same local-first Mac/Windows release pipeline structure used in your other JUCE plugin repos.

- macOS docs: `docs/release-macos.md`
- Windows docs: `docs/release-windows.md`
- Release scripts: `scripts/release/`
- macOS `Kronos - All` + `Release` now auto-runs signing/notarization/pkg packaging (override with env vars documented in `docs/release-macos.md`)

Common commands:

```bash
./scripts/release/macos-cut-release.sh 2.0.0-beta.1
```

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release/windows-cut-release.ps1 -Version "2.0.0-beta.1"
```

## Credits

Created by Jacob Leone (Jack.Lion)
V1 design by Aznadel

## Links

- Website: [\[Jack.Lion Official Website\]](https://jacklionaudio.com)
- Instagram: [\[@jack.lion\]](https://www.instagram.com/jack.lion)
- Gumroad: [\[More plugins\]](https://jacklion.gumroad.com)
- Tech Portfolio: [\[Jacob Leones Tech Portfolio\]](https://jacobleone.tech)

### Contributing Code

- Fork the repository
- Create a feature branch (`git checkout -b feature/NewFeature`)
- Commit your changes (`git commit -m 'Add some NewFeature'`)
- Push to the branch (`git push origin feature/NewFeature`)
- Open a Pull Request

#### Guidelines

- Follow existing code style and conventions
- Update documentation as needed at `./Kronos_Manual/Kronos Manual/Kronos Manual.md`

#### Feature Requests & Bug Reports

- Use the Issues tab on GitHub to submit feature requests or bug reports (**preffered**)
- Clearly describe the proposed feature or bug with relevant details
- For bugs, include steps to reproduce and expected behavior
- For bug reports you may also reach me directly at [jack.lion710@gmail.com](mailto:jack.lion710@gmail.com)

#### Getting Help

- Check existing Issues and Pull Requests before creating new ones
- Review the documentation in the Kronos Manual

I appreciate all contributions that help make Kronos better!

### Private beta activation and updates

Kronos requires a current major-two beta licence before it counts time. Activate with the key from the Jack.Lion Audio Plugins Library on up to two computers. A signed, machine-bound licence lets an activated copy run offline until its expiry; the raw key is not saved. A computer slot is managed in the Library. The optional update check uses only the product, full beta version, platform and channel, verifies the signed response and opens the Library only when requested. No background installer is downloaded.

Signed activation depends on static OpenSSL 3.5.9. For an isolated Mac build use `scripts/build-universal-crypto.sh build/licensing-deps/openssl-universal`; see `docs/release-macos.md`. Windows x64 Release builds use `scripts/Build-WindowsCrypto.ps1` and `KRONOS_OPENSSL_ROOT`; see `docs/release-windows.md`.
