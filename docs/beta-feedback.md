# Beta testers' build: log and report sheet

A beta testers' build of Kronos keeps a diagnostic log and adds **Report a bug or idea…** to the menu.
A regular build has none of it: not the menu item, not the log writer, not the sender, not their words.

## What makes a build a beta build

One compiler definition, `KRONOS_BETA_DIAGNOSTICS=1`, off unless the build command gives it. Everything
beta lives in `Source/Beta/`, and none of those files is in the Projucer project: `PluginProcessor.cpp`
and `PluginEditor.cpp` include them only under the switch, so `Kronos.jucer` and the Visual Studio
projects are the same for both kinds of build. Notes elsewhere in the source go through
`KRONOS_BETA_NOTE`, whose arguments are not compiled without the switch.

Two more definitions say where **Send report** goes. They are bare words, not quoted strings, and the
scheme is always https:

- `KRONOS_BETA_FEEDBACK_BUILD`: the release slug the server is set to accept, `kronos-beta-…`
- `KRONOS_BETA_FEEDBACK_API_HOST`: the report server's host name, supplied by whoever cuts the beta

Without both, the sheet still exports the log but Send report says the build has no report server.

```bash
xcodebuild -project Builds/MacOSX/Kronos.xcodeproj -target "Kronos - All" -configuration Release \
  GCC_PREPROCESSOR_DEFINITIONS='$(inherited) KRONOS_BETA_DIAGNOSTICS=1 KRONOS_BETA_FEEDBACK_BUILD=<slug> KRONOS_BETA_FEEDBACK_API_HOST=<host>' build
```

On Windows the same three definitions can be given without touching the projects through the compiler's
`CL` environment variable (`set CL=/DKRONOS_BETA_DIAGNOSTICS=1 /DKRONOS_BETA_FEEDBACK_BUILD=<slug> /DKRONOS_BETA_FEEDBACK_API_HOST=<host>`).
That path has not been built or run yet.

Remember that the Xcode plugin targets copy what they build into `~/Library/Audio/Plug-Ins`.

## Proving which kind a bundle is

```bash
scripts/check-no-beta-diagnostics.sh path/to/Kronos.vst3 path/to/Kronos.component     # regular: must exit 0
scripts/check-no-beta-diagnostics.sh --expect-beta path/to/Kronos.vst3 ...            # beta: must exit 0
```

It reads every file in the bundle for the marker `KRONOS-BETA-DIAGNOSTICS-BUILD`, the log's file name,
the report routes, the menu item's words and the report address. A regular package that fails it must
not ship.

## The log

`~/Library/Logs/Jack.Lion/Kronos/kronos-beta.log` on Mac, `%APPDATA%\Jack.Lion\Kronos\Logs` on Windows
(`KRONOS_BETA_LOG_DIR` names another folder). One file for every instance and format; it rolls over at
1 MB and keeps one older file.

It holds: the build and its slug, the plugin format, the host, the operating system, the processor's
model, core count and memory; each instance's creation and closing; how the host prepared it; session
state loads and refusals by size and number of days logged; tracking on and paused, the mode, Auto
going idle and coming back; a timer tick that came more than five seconds late (sleep, or a busy host);
the editor opening and closing, the theme, the sort order, which sheet was opened; a backup saved or
not, a restore accepted or refused; a report's journey. A session that never closed its instances is
called out at the start of the next.

It never holds audio, a project or backup name, a file or folder path, a user or computer name, tracked
dates or totals, or anything typed into a report other than its length. The audio thread never writes.

## The sheet

Bug or Feature request, a box to write in, a Log attached switch, and Send report, Export log and Show
log. **Export log** saves the log as a text file and sends nothing. **Show log** shows a copy of exactly
what would be attached. **Send report** follows the Plugins portal's contract: Kronos makes a one-time
proof, opens the portal in the browser with only that proof's digest, the build slug and the kind of
report, and waits up to ten minutes while the tester signs in and approves. Only then is the report
uploaded, once: a one-line summary, the words with the build and system under them, and for a bug the
newest 48 KB of the log. A delivery that cannot be confirmed is said so and never repeated by itself;
the words stay in the box. A bug report needs the log; a feature request can go without. The report and
its send belong to the plugin instance, so closing the window while approving loses nothing.

## Checks

`Source/Beta/KronosBetaTests.cpp` runs with the embedded suite in a build that has both
`JUCE_UNIT_TESTS=1` and `KRONOS_BETA_DIAGNOSTICS=1`. It replaces the browser and the server with
stand-ins, so nothing is opened and nothing is sent.

## Pilot build and checks: December 6, 2026

Pilot slug: `kronos-beta-feedback-pilot-1`. Kronos needs no licence for a report, only a verified Plugins
account (plugins-web `docs/quiver-beta-feedback.md`, read at `6e377ab`). Source: this branch at `355d3fd`.
Nothing was installed, signed, packaged, pushed or sent, and neither the real portal nor the real
server was contacted: the web rollout and the one live inbox test are Codex's.

Local artifacts (Release, universal, unsigned), under `Builds/MacOSX/` of this worktree
(`/Users/jacobleone/workspace/kronos-beta-feedback`):

| | VST3 | AU | Standalone |
|---|---|---|---|
| Beta, pilot slug | `build-beta/Release/Kronos.vst3` (binary SHA-256 `6786d009cc56174b...`) | `build-beta/Release/Kronos.component` (`12dabb323066a398...`) | `build-beta/Release/Kronos.app` |
| Regular | `build-regular/Release/Kronos.vst3` (`a0f5d2b7412afc9e...`) | `build-regular/Release/Kronos.component` (`2059db82b33cdaf0...`) | `build-regular/Release/Kronos.app` |

The beta ones were built with `KRONOS_BETA_DIAGNOSTICS=1 KRONOS_BETA_FEEDBACK_BUILD=kronos-beta-feedback-pilot-1
KRONOS_BETA_FEEDBACK_API_HOST=<the contract's current API host>`; the regular ones with none of them.
They were built from a scratch copy of the Xcode project with every `Library/Audio/Plug-Ins` path
repointed, and a hash and date listing of the installed `Kronos.vst3` and `Kronos.component` taken
before and after is identical.

Regular build exclusion: `scripts/check-no-beta-diagnostics.sh` reports `clean` for the three regular
bundles (exit 0) and `BETA DIAGNOSTICS FOUND` for the beta VST3 (exit 1); `--expect-beta` passes on the
three beta bundles (exit 0). `strings` of the regular VST3 and AU has 0 lines for the marker, the slug,
the server, the portal, the routes, the log's name and the sheet's words; the beta binary holds the
marker, the slug, the portal host and the server host.

Mock result: the embedded suite plus the three beta test groups (`KronosBetaTests.cpp`) passed in a
Debug Standalone built with `JUCE_UNIT_TESTS=1 KRONOS_BETA_DIAGNOSTICS=1` and run through
`scripts/run_tests_macos.sh Debug --skip-build`, with `KRONOS_BETA_LOG_DIR` pointing at a scratch folder
and the browser and the server replaced by stand-ins. Renders of the menu and the sheet (dark, light,
empty, waiting, sent) were looked at.

Not done: Windows (nothing compiled; the `CL` route and the `bcrypt` random source are untried), any
real host, pluginval and auval on these artifacts, a launch of the pilot Release binaries, and the real
browser opener and HTTP transport, which have only ever been replaced by stand-ins.
