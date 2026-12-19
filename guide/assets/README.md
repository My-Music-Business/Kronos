# Kronos user guide screenshots

The guide builder (`tools/build-kronos-guide.py`) crops, scales and numbers these on the PDF page. The
files themselves are used without changing their pixels. All are 1200 x 900 captures (the 600 x 450
window at 2x) from the headless snapshot tool, taken from a JUCE 8.0.15 beta testers' build of commit
046b40c on `claude/kronos-2.1-beta` on December 18, 2026. They show illustrative test data
(152:53:55, 28 days, November 1, 2026). None contains a licence key, an account or a personal detail;
the licence end date shown is an example.

To swap a capture, replace the file here, or change its name in `IMAGES` at the top of the builder:
one line per figure. Crops and pins are fractions of the image, so a 600 px or a 1200 px capture of
the same view needs nothing else. After a swap, rebuild and look at the page: check that each numbered
pin still lands on its control.

| File | SHA-256 (first 16) | Used for |
|---|---|---|
| `dark-tracking-1200.png` | `803e84a52ee750f1` | Cover, Meet Kronos, header, dial, readouts, session list |
| `auto-menu-1200.png` | `58a460558d737980` | The menu in a beta build, Auto mode, chip reading IDLE |
| `light-menu-1200.png` | `74bb8e2e215dcc0c` | Light theme (cropped to the session rows, below the open menu) |
| `backup-1200.png` | `30faac76ef275cd6` | Backup sheet |
| `restore-confirm-1200.png` | `f60aba29f052e63a` | Restore confirmation |
| `activate-1200.png` | `ed976500068f0c85` | Activate Kronos sheet, no key saved |
| `licence-1200.png` | `495587f3623b0137` | Licence sheet on an activated computer (example date) |
| `report-1200.png` | `46169ca5d7dde971` | Report a bug or idea sheet |
| `about-1200.png` | `36b158e43afb5f3e` | Not used in the guide yet |
| `auto-idle-1200.png` | `28f876163e98a61e` | Not used in the guide yet |
| `paused-1200.png` | `9cf44b5642d2317a` | Not used in the guide yet |

If a file named in `IMAGES` is missing, the builder draws a labelled stand-in for the activation,
licence and report figures and prints which ones it drew. A release build should print none.

The About sheet has a clean capture (`about-1200.png`, v2.1.0) but no figure: the guide describes it in
words on the last page. Add a `FIGURES` entry and a `<!-- figure:about -->` line to place it.

December 18: activation, licence, menu and update-sheet captures were replaced from the isolated native title-corrected Standalone build; the menu screenshot uses the regular diagnostics-off build and its caption explains the additional beta report item. The signed update version and note are explicitly fictional snapshot fixtures.
