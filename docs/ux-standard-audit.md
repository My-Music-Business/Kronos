# Kronos against the plugin UX standard

Audit of `main` at `91bb732` (2.0.0 plus Auto mode) against the plugin UX standard Jacob approved on December
13, 2026 (`~/workspace/standards/plugin-ux.md`). Done December 14, 2026 by Claude (chat
`6104c20c-775d-4f1a-86c5-edb5d47596e9`) on Jacob's direction: "After that we need to assess kronos for UX
standards. Should be pretty easy since its a simpler interface". The beta build was read on
`claude/kronos-beta-feedback` (`fdbf766`, local only).

Read from the source, the manual and the docs. Nothing was tried in a host, and nothing was built. Items a
host would settle are listed as not checked.

## What Kronos is, for this standard

One window of buttons and readouts: a header (status chip, theme toggle, menu), the dial with Start/Pause,
five time readouts, and the sessions list with Recent and Longest. The menu holds Manual and Auto, Back up,
Restore and About; each of the last three opens a sheet. There are no knobs, sliders, presets or sound
settings, and the audio passes through untouched.

So these sections do not apply: 1 (knobs and drags, apart from typing in 1.3), 5 (presets and A/B), 6.4
(compact view), 7.2 (GPU) and 10.1 to 10.2 (bypass and output protection).

## Jacob's rulings, December 14, 2026

His rulings, answering the calls below: a click outside closes a sheet; no undo; new instances
remember the theme; Kronos checks for updates; and the old licence references go before the next release.

- **Sheets (gap 4): built.** A click on the dimmed area closes any sheet and does nothing else. The backup
  sheet keeps the typed name while the plugin is loaded, so closing it loses nothing.
- **Undo (gap 5): Kronos's departure from 4.1 and 4.2.** No undo. Cmd-Z and Ctrl-Z stay with the host.
  Restore keeps asking first (4.4).
- **Theme (gap 9): built.** Choosing a theme with its button makes it the one new instances start in, kept in
  `Application Support/Jack.Lion/Kronos/settings.xml` (macOS) or `AppData\Jack.Lion\Kronos\settings.xml`
  (Windows). A saved session still restores its own theme.
- **Update notices (gap 10): yes.** Kronos checks for updates although it has no activation; the standard's
  12.1 now says so for Kronos. It needs its look drawn on a canvas first, a public key to check the portal's
  signed answer, and the portal's route to answer for Kronos (Codex's MUS-157). Not built.
- **Tests.** Both rulings have embedded tests (the theme default with a temporary settings file; a click
  outside each sheet, and the backup name surviving it). All tests pass in the Standalone test app; the
  JUCE focus assertion they print also appears, seven times, on untouched `main`.
- **Old licence: removed.** The licence file, the README's License section and the licence line in the About
  footer and the redesign prototype are gone (`7f2aebf`). Kronos moved to JUCE 8.0.15, as QUIVER uses, on
  Jacob's choice (December 18, 2026).

## Gaps

In rough order of value. "Look" means the change shows on screen, so it is drawn and approved on a canvas
before any native work.

1. **The window size is forgotten (6.3).** The editor opens at 600 x 450 every time
   (`PluginEditor.cpp`, `setSize(baseWidth, baseHeight)` in the constructor). The standard's way, from
   mi-ports: keep the size in the plugin's state, and keep the last size as the default for new instances in
   a settings file. No look.
2. **No control has a tip (8.1).** There is no tooltip anywhere. The play, theme and menu buttons are icons
   only. The standard also wants a way to turn tips off (7.4). Look: the tip's style, and where its switch
   goes (a menu item is the obvious place).
3. **Motion cannot be turned down (7.3).** The dial animates at 30 frames a second while counting, the theme
   cross-fades, sheets slide and the header animates while counting. `motionEnabled` exists but only the snapshot tool sets
   it. The standard wants the system's Reduce motion setting followed from the start, plus a control. Look: a
   menu item.
4. **Done (Jacob's ruling): a click outside closes a sheet.** Was: **A click outside a sheet does nothing (2.1).** Deliberate: `KronosSheetHost::mouseDown` says the scrim
   "does not dismiss it, so a stray click cannot throw away a half-typed backup name". Rule 2.1 is Jacob's own
   (December 13). Two ways to meet both: keep the backup name as a draft so a click outside can close every
   sheet (QUIVER's report sheet keeps its draft the same way), or record this as Kronos's departure, with the
   reason. Jacob's call.
5. **Settled (Jacob's ruling): no undo, a recorded departure.** Was: **No undo (4.1, 4.2).** The edits are Start/Pause, theme, sort, mode and Restore. Restore already asks
   first, with Keep focused (4.4 met). With no undo, Cmd-Z and Ctrl-Z go to the host, which undoes the host's
   own last step. The options: record a departure (nothing in Kronos is worth undoing, and Restore asks), or
   add Undo for Restore only. Jacob's call.
6. **The beta build's About does not say "beta" or show the commit (8.2).** The log already carries both.
   On the beta branch. No new look beyond one line of text in the existing About sheet.
7. **The version needs a bump at the next release.** `main` still reads 2.0.0, though Auto mode came after
   the 2.0.0 bump, so About cannot tell the two builds apart (8.2).
8. **Done: the manual's Tips now name the keys.** Was: **The keys are not in the manual (3.5).** Tab moves through the controls, Space or Return presses one,
   Escape closes the menu or a sheet. The manual names none of them. Text only.
9. **Done for the theme (Jacob's ruling); sort and mode still start Recent and Manual.** Was: **New instances always start dark, Recent and Manual (7.1).** Kronos has session settings only (saved with
   the project, never automated, as 7.1 wants) and no machine defaults. Someone who works in the light theme
   switches it in every new project. Optional; it needs a place in the menu. Jacob's call.
10. **Settled (Jacob's ruling): Kronos checks; 12.1 amended. Not built.** Was: **Update notices (12) cannot apply as written.** Rule 12.1 limits checks to activated copies, and Kronos
    has no activation. A free plugin would need Jacob to extend the rule first.
11. **The beta build is unmerged (11).** `claude/kronos-beta-feedback` is local only. The repo is public, so
    pushing it needs Jacob's OK.

## Met

- 1.3: the backup name field: Return backs up, Escape cancels.
- 2.1 to 2.3, 2.5 to 2.7 for the menu: a full-window layer catches a click outside and only closes the menu;
  Escape closes it; one menu or sheet at a time; closing without a choice changes nothing; Manual or Auto and
  Recent or Longest show the current choice.
- 3.1: clicks never take keyboard focus (`setMouseClickGrabsKeyboardFocus(false)`), so Space stays with the
  host's transport. 3.4: an open sheet takes Escape.
- 4.4: Restore asks "Replace this project's log?" with Keep focused.
- 6.1, 6.2, 6.6: resizes from the corner at 4:3 between 400 x 300 and 1200 x 900; one transform scales
  everything, the menu and sheets included; 600 x 450 fits a laptop screen.
- 7.1: theme, sort and mode are saved with the project and are not automatable.
- 8.2: About shows the version from the build. 8.3: the manual is bundled in the installer and covers 2.0.0
  and Auto mode. 8.4: plain words (founder direction of November 1: no Greek words).
- 9.1: every button has an accessible title; the readout reports the project time. 9.2: the status chip says
  TRACKING, PAUSED or IDLE in words.
- 10.3: the embedded test suite saves and restores state and compares the two.

## Not checked (needs a host)

- 2.4: the menu stays open when the window loses focus. It is drawn inside the window, so it never hangs over
  the host the way a JUCE pop-up menu would.
- 3.1: after a menu opened with the mouse closes, whether keys go straight back to the host. The menu takes
  focus while open so that Escape works.
- 3.2 and 9.3: arrow keys inside the menu and the sessions list.
- 6.1: readability at the smallest size. The smallest text is 9 to 10 px at 600 x 450, so about 6 to 7 px at
  400 x 300.
- 6.5: Windows display scaling at 150 and 200 %.

### December 18 follow-up — signed beta and native update work

Jacob held the prior 2.1.0-beta.1 packaging for required signed activation and two computers, plus update notices. He approved `docs/redesign/Updates.dc.html` with **“Use this layout”** on December 18. The native worktree implements the current beta-only signed activation/update contract as a source candidate. A new signed build, installer checks, native captures and portal release verification are separately required. The previous native artifacts remain held; no beta links or emails were sent by this work.

### December 18, 23:08 ET — paused native checkpoint

The isolated `codex/kronos-signed-beta` worktree compiled the latest native signed activation/update sources against the newly built pinned OpenSSL 3.5.9 universal archive (Intel min macOS 10.13; arm64 min 11). The x86_64 scratch Standalone Release build and complete embedded JUCE suite both returned zero. Native tests verified Ed25519 test signatures, product/major/machine/expiry binding, production key refusing fictional signers, malformed unsigned cache refusal, beta version ordering, and signed update platform/age separation. No production credentials, activation or update request were used. The actual native update mark, sheet and menu screenshots were inspected. The sheet currently lacks the approved “Update available” heading, and long-note layout needs a final visual check before a release build. New guide draft renders 27 A4 pages without overflow; final native screenshot incorporation and PDF checksum remain pending. No installer was installed, signed for distribution, notarized, or published. Paused at Jacob's request; complete the visual correction, final guide and affected native checks after resumption, then build and qualify both installers. The prior candidate artifacts remain retained. The native source checkpoint is local only to avoid starting Windows CI while paused.

### December 18, 23:53 ET — resumed corrected candidate

The title/badge now match Jacob's already approved update canvas. The actual 600 px native sheet, header and 200-character unbroken-note screenshot were visually inspected. The title appears, the complete long note wraps and all three actions remain visible. The isolated x86_64 Standalone Release build and embedded test suite returned zero again. The regular Standalone binary was retained and `check-no-beta-diagnostics.sh` returned clean. The updated exact PDF uses current native activation/menu/update-sheet captures and explains the signed licence, slot management and opt-out update check. Its 27 A4 pages passed the renderer's fit checks and affected-page visual review. SHA-256 `62a9e5b3b75c313b09769f23cb31591ed239a9c9008931abf1486f49fc9fe8d2`. The regular menu image is labelled as such; beta report remains an additional item. A new universal Mac beta build with existing beta-only diagnostics is running; Windows CI will build the same source/guide. No production publication, signing/installer acceptance or test account activation has yet occurred for this successor.

### December 19, 00:16 ET — replacement installers qualified

The production beta native source and 27-page guide are frozen at `3f37e070c5aaf75b4db9290a6b55f5087cb62a1d`. The replacement universal Mac AU/VST3/Standalone builds passed the beta diagnostics/build checks and embedded suite, strict-level-10 VST3 pluginval, and direct scratch AU loading. The regular isolated Standalone build passed the diagnostic-marker absence check. The developer-signed Mac package also carries the optional activation setup app and OpenSSL licence notices. Packaging-only source `965bdb7a38e96388ddb209d2aca8d6d5fe5c1238` retains identical native and guide source. Apple accepted original notarization `d5fdedc0-2d9f-4054-bbe5-50bf65b5392b`; stapling, validation, and Gatekeeper acceptance passed. Final `Kronos-2.1.0-beta.1.pkg` SHA-256 `0af7d40d1d8f0b7e6895f83ca485ec7f7c0c789eefb2d65c6b83799d1aa1e174`, 34,496,810 bytes.

[Windows CI run 50445964449](https://github.com/My-Music-Business/Kronos/actions/runs/50445964449) succeeded on the same native/guide source, including pinned static OpenSSL, installer build/test, clean install, exact packaged guide and uninstall. The verified `Kronos-Windows-x64-setup.exe` SHA-256 is `425bc71a17fa4706589774da5b765a0c80304abe457bc4c5aa2eeb310f021cbe`, 9,817,726 bytes. The exact artifact was retained locally; GitHub retention is 30 days through January 18, 2027. Both packages use the same guide SHA-256 `62a9e5b3b75c313b09769f23cb31591ed239a9c9008931abf1486f49fc9fe8d2`. These are replacement packages for the held prior candidate. The actual production signed API, controlled verified-account activation/two-slot evidence and current release registry/portal publication remain outstanding. No installed plug-in was overwritten and no beta invitation, key, email or production action was performed by these native checks.
