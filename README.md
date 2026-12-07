# Kronos

An open-source time tracker for music production sessions in your DAW.

<p align="center">
  <img src="./Kronos_Manual/Kronos%20Manual/manual_screenshots/Kronos%20v2%20Dark.png" alt="Kronos UI">
</p>

[User guide](Kronos_Manual/Kronos%20Manual/Kronos%20Manual.md) · [Contributing](CONTRIBUTING.md) · [Issues](https://github.com/My-Music-Business/Kronos/issues)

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

Use an installer published through an official release, or build from source using the steps below. A GitHub Actions test run is build evidence. Its artifacts may expire.

### Supported Formats

- macOS: Audio Unit and VST3
- Windows x64: VST3 and Standalone

### System Requirements

- Windows 10 or later
- macOS 10.13 or later
- A DAW that supports VST3 or AU plugins

## Building from Source

### Prerequisites

- JUCE Framework v7.0.12
- C++20 compatible compiler
- Visual Studio 2022 (Windows) or Xcode (macOS)

### Build steps

Install [Git LFS](https://git-lfs.com/) before cloning. The manual's screenshots use Git LFS.

```bash
git lfs install
git clone https://github.com/My-Music-Business/Kronos.git
cd Kronos
git lfs pull
```

Open `Kronos.jucer` in [Projucer from JUCE 7.0.12](https://github.com/juce-framework/JUCE/releases/tag/7.0.12). Set the JUCE module paths for your machine, then save to generate the Xcode or Visual Studio project. Start with the standalone target for development. See [Contributing](CONTRIBUTING.md#build-and-test) for the test commands and how to keep development builds separate from a DAW installation.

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
- `/JuceLibraryCode` - Generated project code and embedded resources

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

The maintainer release scripts package and test the installers. The macOS release uses Developer ID signing and Apple notarization.

- [macOS release instructions](docs/release-macos.md)
- [Windows release instructions](docs/release-windows.md)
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

## Contribute

Read [CONTRIBUTING.md](CONTRIBUTING.md) to build, run the tests, and open a pull request. Use [GitHub Issues](https://github.com/My-Music-Business/Kronos/issues) for bugs and feature requests.

## License

Kronos is licensed under the GNU General Public License, version 3 or later. See the [copyright and licence notice](LICENSE) and the [full GPLv3 text](COPYING). The embedded fonts have their own notices in [Resources/fonts](Resources/fonts).
