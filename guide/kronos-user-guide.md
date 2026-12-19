# KRONOS
## USER GUIDE / 2.1.0 BETA

Know where your studio hours go.

A practical guide to tracking time in your DAW projects.

Jack.Lion Audio

December 2026 edition

<!-- page -->

# Quick start
## Track your first session in two minutes

1. Add Kronos to a track. Open a project and insert Kronos as an audio effect on a track you plan to keep. Audio passes through it untouched, so any track will do.
2. Activate it once. The first time the window opens, Kronos asks for your licence key. Paste the key from your Library at https://plugins.jacklionaudio.com/ and press Activate. You need an internet connection for this step.
3. Watch the clock run. A new Kronos starts by itself once it is activated. When the chip at the top reads TRACKING, it is counting. Press the button in the middle of the dial to pause, and press it again to carry on.
4. Save your project. Your time is stored inside the project, so it is kept when your DAW saves.

<!-- diagram:start -->

## What the chip at the top tells you

<!-- diagram:status -->

Kronos keeps counting while its window is closed. Open it whenever you want to see where a project stands.

> Try this now. Let the clock run for a minute, save the project, close it and open it again. The minute you just worked is still there under PROJECT TIME and TODAY.

<!-- page -->

# Find your way
The quick start gets the clock running. The pages after it explain every part of the window, how Kronos decides what counts, and how to keep your log safe. Choose a starting point or click any page number. Use Contents in any footer to come back here.

<!-- quick-links -->

<!-- contents -->

## About this edition
This guide covers Kronos 2.1.0 beta, December 2026. Kronos runs as an AU or VST3 plugin on macOS and as a VST3 plugin on Windows, with a standalone app alongside. The pictures come from a development build with numbered labels added, so the dates and totals in them are examples. Wording on your screen may differ slightly from a picture.

<!-- page -->

# Install on macOS
## Run the installer
1. Save your projects and quit your DAW.
2. Open the Kronos `.pkg` from your Library downloads.
3. Leave Kronos VST3, Kronos AU and Kronos User Guide ticked, or untick the parts you don't need.
4. Finish the installer and approve the macOS administrator prompt.
5. Open your DAW. If Kronos is missing from the plugin list, rescan plugins.

Choose AU for a DAW that uses Audio Units and VST3 for a DAW that uses VST3. If your DAW loads both, pick one format and stay with it for a project. The page on copies and formats explains why.

## Where the files go
<!-- cols:118 -->
| Part | Location |
| VST3 plugin | `/Library/Audio/Plug-Ins/VST3/Kronos.vst3` |
| AU plugin | `/Library/Audio/Plug-Ins/Components/Kronos.component` |
| User guide | `/Library/Application Support/Kronos/User Guide` |
| Kronos app | `/Applications/Kronos.app`, when your installer includes the standalone app |

The installer can also install for your user account only. In that case the same folders are used inside your home folder, starting at `~/Library`.

> Kronos shows up in your DAW as Kronos, made by Jack.Lion. It is an effect, so look for it where your DAW lists audio effects. Some DAWs file it under Tools.

## Remove Kronos from a Mac
Quit your DAW, then delete `Kronos.vst3` and `Kronos.component` from the folders above. Delete the User Guide folder and the app if you installed them.

Your time logs stay inside your projects, and your backups stay in their folder, so removing the plugin loses no time. If you are finished with Kronos on this Mac, open Licence in the Kronos menu and remove the local licence, then free the computer slot in your Library before you delete the plugin.

<!-- page -->

# Install on Windows
## Run Setup
1. Save your projects and close your DAW.
2. Run the Kronos Setup program from your Library downloads. Windows asks for administrator approval.
3. Choose the parts you want: Standalone app, VST3 plugin and User Guide.
4. Accept the suggested folders unless your DAW scans a different VST3 folder.
5. Open your DAW and rescan plugins if Kronos is missing from the list.

Kronos for Windows is a 64-bit VST3. The beta installer is unsigned, so Windows may show a blue SmartScreen panel. Choose More info, then Run anyway, when the file came from your Jack.Lion Library.

## Where the files go
<!-- cols:118 -->
| Part | Default location |
| VST3 plugin | `C:\Program Files\Common Files\VST3` |
| Standalone app | `C:\Program Files\Kronos\Kronos.exe` |
| User guide | `C:\Program Files\Kronos\User Guide` |

## The standalone app
The standalone app is Kronos in a window of its own, with no DAW around it. It is useful for entering your licence key and for trying the controls. On Windows the last page of Setup offers to open it straight away so you can enter your key. Activating in the app also activates the plugin on that computer.

Inside a DAW, each project carries its own log. The app has no project, so treat its clock as a place to try things. Manual is the mode to use there.

## Remove Kronos from Windows
Open Settings, then Apps, then Installed apps. Find Kronos and choose Uninstall. Your projects keep their time logs and your backups stay in their folder. Remove the local licence with Licence in the Kronos menu and free the computer slot in your Library if you are finished with Kronos on this computer.

<!-- page -->

# Activate Kronos
Kronos 2.1.0 needs a licence key before it counts time. You can activate up to two computers with the same key. Every project and format on an activated computer is covered.

<!-- figure:activation -->

## Enter your key
1. Open Kronos. While no valid signed licence is saved on this computer, the chip at the top reads LOCKED and the Activate Kronos sheet opens by itself.
2. Press Get a key to open https://plugins.jacklionaudio.com/ in your browser. Sign in, open your Library and copy your Kronos key.
3. Paste the key into the field. The Activate button lights up once the field has text in it. Press it, or press Return.
4. Kronos checks the key online and verifies the signed licence returned for this computer. When the sheet reads Kronos is activated, press Done. The raw key is not stored by the plugin.

01 / Licence key. Kronos keys start with `KRONOS-` and are 39 characters long. 02 / Get a key opens the Plugins site. 03 / Activate sends the key to be checked. 04 / Status. The line under the field tells you what the check found.

## Before you activate
Until Kronos is activated, nothing is counted, and pressing Start opens the Activate Kronos sheet. Time already saved in a project is kept and shown, so you can still open an older project and read its totals. A new Kronos that was waiting starts counting by itself once your key is accepted.

> One activation covers the AU, the VST3 and the standalone app on that computer. A key entered in one of them is there for the others the next time they open.

<!-- page -->

# Your licence, day to day
<!-- figure:licence -->

## The Licence item in the menu
Open the menu at the top right and choose Licence. Until you activate, the same item reads Activate Kronos.

01 / The date your licence runs until. 02 / Remove from this computer deletes the local signed licence, and Kronos locks until a key is entered again. Manage the server computer slot from your Library. 03 / Done closes the sheet.

## Refresh your licence
If Jack.Lion extends your access, enter the existing key again while connected. Activation refreshes the signed expiry and preserves the same computer slot. Your raw key is only used for the online activation and is not retained in the settings file. If upgrading from an earlier unsigned beta, copy your key from the Library and activate again.

## Working offline
The first activation needs the internet. After that, Kronos keeps working without a connection until your licence's end date. If you travel with a laptop or keep your studio computer offline, check the end date in the Licence sheet before you leave.

## When access ends
At the signed expiry, the chip reads LOCKED and Kronos stops counting until it has a valid signed licence. A licence withdrawn on the server cannot be activated or refreshed. An already issued offline licence remains usable until its signed expiry. Your saved time is never deleted. Every project still opens and shows its full log.

## A second computer
Install Kronos on the other computer and activate it there with the key from your Library. Your time travels inside your projects, so a project opened on the second computer shows the same log. When you stop using a computer, remove the local licence and use Licences & computers in your Library to free its slot. Two slots can be occupied at a time. Removing a licence changes nothing in your projects.

<!-- page -->

# Check for updates
When an activated copy of Kronos opens its window, it checks for a newer beta at most once a day on that computer. There is no check while a host renders offline. If the copy is unactivated, expired or unable to reach the service, no update notice appears.

## The Update mark
<!-- figure:update -->
If there is a newer signed beta release, a small UPDATE mark appears in the header. Click it to see the version and a short release note. Download opens your Library, where you can sign in and choose your Mac or Windows installer. Kronos never downloads or installs an update automatically.

**Skip this version** hides the mark until a newer version is available. **Dismiss** hides it until the next daily check. To turn the checks off, open the menu and toggle Check for updates. It is on by default.

## What the check sends
Kronos sends only the product name, installed beta version, operating-system platform and beta channel. The response is signed. The check sends no licence key, account, computer identifier or project path. In a beta build, the log records whether the check succeeded or was unavailable, without recording the destination address.

<!-- page -->

# Meet Kronos
<!-- figure:interface -->

## Read the window
01 / Header. The status chip says whether time is being counted. Beside it are the theme button and the menu.

02 / Dial. The button in the middle starts and pauses the clock. The two rings around it show progress through the current minute and the current hour.

03 / Project time. All the time counted in this project, in hours, minutes and seconds.

04 / Today, daily average and longest day. Three smaller readouts that put the big number in context.

05 / Sessions. One row for each day you worked on the project, with a bar that compares the days.

06 / Recent and Longest. Sort the list by date or by time.

> Kronos processes no audio. Whatever comes into the track goes out unchanged, with no added delay, so you can leave it on any track for the life of the project.

<!-- page -->

# The header and the dial
<!-- figure:header -->

| Label | Control and purpose |
| 01 | Status chip. TRACKING means time is being added. PAUSED means you stopped the clock. IDLE appears in Auto mode while Kronos waits for you. LOCKED means Kronos needs a licence key. |
| 02 | Theme. Switches between the dark and light themes. |
| 03 | Menu. Holds the tracking mode, Back up, Restore, Licence, Check for updates and About Kronos. Beta builds add Report a bug or idea. |

<!-- figure:dial -->

| Label | Control and purpose |
| 04 | Start and Pause. Press the middle of the dial. The icon shows what a press will do: a triangle starts the clock and two bars pause it. |
| 05 | Outer ring. Fills once for every minute of project time. The small diamond at its tip marks the current second. |
| 06 | Inner ring. Fills once for every hour of project time. |

The rings follow project time, so they move only while Kronos is counting. While it counts, the dial's ornaments turn slowly and the seconds in the big readout are drawn in red.

<!-- page -->

# Read your time
<!-- figure:readout -->

<!-- cols:118 -->
| Readout | What it shows |
| 01 PROJECT TIME | Everything counted in this project since Kronos was added to it. Hours keep growing past 99. |
| 02 THIS RUN | Time counted since you last pressed Start, or since the project loaded. Pausing keeps the figure on screen and the next Start begins a new run from zero. In Auto mode, coming back from IDLE carries on the same run. |
| 03 TODAY | Time counted today, by your computer's calendar. |
| 04 DAILY AVG | Project time divided by the number of days that have any time on them. Days you didn't open the project are left out. |
| 05 LONGEST DAY | The largest total for a single day. |

## How the numbers fit together
PROJECT TIME is the sum of the days in the session list. TODAY is the top row of that list when it is sorted by Recent. The number of days used for the average is the count shown next to SESSIONS. In a project begun with a very early version of Kronos, the total can also include time from before daily figures were kept.

An example: a project with 12 hours over 4 working days shows a daily average of 03:00:00, whether those days were in one week or spread over three months.

> THIS RUN is the one to watch for a single sitting. Glance at it when you pause for a break to see how long you have been at it.

<!-- page -->

# The session list
<!-- figure:sessions -->

01 / Days logged. The number of days with time on them.

02 / Recent and Longest. Recent puts the newest day first. Longest puts the day with the most time first, and days with equal time are listed newest first. Your choice is saved with the project.

03 / Day. Each row starts with a small symbol and three letters for the day of the week. Today's row reads TDY and is drawn in the accent red.

04 / Bar. The bar compares each day with your longest day, which fills the whole track. The longest day's bar is the brightest, and today's bar is red.

05 / Time. The day's total in hours, minutes and seconds. Today's figure counts up live.

## Scroll through the project's history
Five rows fit in the list at its normal size. Scroll with the mouse wheel or trackpad to reach older days, or drag the thin scrollbar at the right edge.

## When a row appears
A row for today appears when the project loads or when Kronos starts counting on a new day. It can read 00:00:00 for a while, for example when you open a paused project to check its totals. A day with no time on it is left out of the days count and the daily average.

<!-- page -->

# Manual and Auto tracking
<!-- figure:menu -->

Kronos has two ways of deciding when to count. Open the menu and choose MANUAL or AUTO in the MODE row. The choice is saved with the project, and a new Kronos starts in Manual.

## Manual
Manual counts from the moment you press Start until you press Pause. It keeps counting when you switch to another app, when the transport is stopped and when the Kronos window is closed.

Use Manual for a focused block of studio time, for practising with a MIDI keyboard, or for work that moves between several apps. Pause the dial when you take a break.

## Auto
Auto counts only while you are working in your DAW. It watches for playback, recording, and mouse or keyboard activity, and it stops the clock when you step away. The chip reads IDLE while it waits and returns to TRACKING by itself when you come back.

Use Auto when you want an honest figure without having to remember the Pause button.

## Start and Pause still work in Auto
The button in the middle of the dial is the main switch in both modes. PAUSED means nothing is counted, whatever the mode. IDLE means Start is on and Auto is waiting for activity.

> A good way to begin is a day in Manual, so you see the clock behave, and then a switch to Auto once you trust it in your DAW.

<!-- page -->

# What Auto counts as work
<!-- diagram:auto -->

## Playback and recording
While your DAW is playing or recording, Auto counts. This holds even when another app is in front, so listening back to a mix while you answer a message is counted.

## The five-minute rule
With the transport stopped, Auto counts while your DAW is the app in front and you have used the mouse or keyboard within the last five minutes. Five minutes leaves room to think, read a lyric sheet or listen to the room.

<!-- diagram:idle -->

The quiet minutes inside that window are counted. Once five minutes pass with no input, the chip changes to IDLE and the clock stops. With the DAW in front, the next movement of the mouse or press of a key starts it again within about a second.

## Leaving the DAW
When you switch to another app with the transport stopped, Auto goes IDLE straight away. Time in a browser, a messaging app or a file manager is left out. Come back to the DAW and the clock carries on.

> Auto reads only how long ago the last input happened, never which keys you press or what you click.

<!-- page -->

# Where Auto needs a hand
Auto works from what the computer can tell it. A few ways of working look like stepping away even though you are hard at work. In each of these cases Manual gives the right figure.

| Your situation | What happens in Auto |
| Playing a MIDI keyboard or pads with the transport stopped | Notes from a controller are not mouse or keyboard input. After five minutes without touching the computer, Kronos goes IDLE. |
| Working on a control surface or hardware mixer | The same applies. Faders and knobs on hardware don't count as input. Playback and recording still count. |
| A DAW that runs plugins in a separate process | Kronos can't tell that the DAW is in front, so editing with the transport stopped is not counted. Playback and recording still count. Some hosts call this sandboxing or bridging. |
| Editing samples or writing lyrics in another app | Time outside the DAW is not counted unless the DAW is playing. |
| The standalone app | There is no transport, and the app counts only while its own window is in front. |

## Check Auto in your DAW
1. Choose AUTO in the menu and make sure the chip reads TRACKING.
2. Stop playback and switch to another app. The chip should change to IDLE within a second or two.
3. Click back into your DAW and move the mouse. The chip should return to TRACKING.
4. Press play, switch to another app and look at Kronos. It should still read TRACKING.

If step 3 fails and the chip stays on IDLE while you edit, your DAW is hosting Kronos in a separate process. Use Manual in that DAW, or look in the DAW's plugin settings for a way to load Kronos inside the main program.

<!-- page -->

# Days, midnight and time zones
## A day is your computer's calendar day
Kronos files each second under the date shown by your computer's clock at that moment. A day runs from midnight to midnight in your local time.

## Working across midnight
A session that runs past midnight is split at midnight. Each part goes to its own day, and the project total is unchanged.

<!-- diagram:midnight -->

After midnight, TODAY starts again from zero and a new row appears at the top of the session list.

## Travel and time zones
Days already in the log keep the dates they were recorded under. If you record on a Tuesday in New York and open the project in Tokyo, that work still shows as Tuesday. New time is filed under the local date wherever you are. Changes to daylight saving time are handled the same way and no time is lost or doubled.

## Sleep and closed lids
Time while the computer is asleep is not counted. When Kronos sees a gap of more than five minutes since it last counted, it treats the gap as an interruption and carries on from the present moment. A pause shorter than that, such as a lid closed for a minute, is counted. A project left open on a sleeping laptop overnight does not gain a night of hours.

A computer that stays awake is different. In Manual, Kronos counts for as long as the project is open and the clock is running, so pause it or use Auto if you tend to leave projects open.

## If the clock is changed
If the computer's clock is set back, or jumps ahead by more than five minutes, Kronos skips the jump and keeps your totals as they were.

<!-- page -->

# Where your time lives
<!-- diagram:saved -->

## Saved with the project
Kronos keeps its log inside your DAW project, in the same place a compressor keeps its settings. The log holds the project total and the time for each day. The tracking mode, the theme, the sort order and whether the clock was running are saved with it.

When you open the project again, Kronos comes back the way you saved it. A project saved while tracking starts counting again when it loads. A project saved while paused stays paused until you press Start.

## Save before you close
Your DAW writes the log to disk when it saves the project. If you close a project without saving, the time since the last save is lost along with your other changes. Make saving part of finishing a session.

> The project file is the only place the log is kept, which is why a backup is worth making before big changes.

## One Kronos for each project
Use a single Kronos in a project. Two of them on different tracks keep two separate logs and each counts on its own, so their totals drift apart.

Put Kronos on a track that will stay for the whole project, such as a utility or reference track. Deleting the track or removing the plugin removes its log. Make a backup first if there is any chance you will want the log again.

## Starting a log from zero
Kronos has no reset button. To start a project's log again, back up the old log if you want to keep it, remove Kronos from the track and add a fresh one.

<!-- page -->

# Copies, templates and formats
Because the log lives in the project, it follows the project file. This table shows what that means for the ways projects get copied and moved.

<!-- cols:138 -->
| What you do | What happens to the time |
| Save As, or save a new version | The new file starts with all the time counted so far. From then on, time is added to whichever file is open, so the two totals grow apart. |
| Duplicate a project in Finder or Explorer | The same as Save As. Each copy holds the log as it was when the copy was made. |
| Open an older version or an autosave | You see the log as it was when that version was saved. |
| Start from a template that contains Kronos | The new project begins with whatever the template's Kronos had counted. Build the template with a fresh Kronos so it carries only a few seconds. |
| Move the project to another computer | The log comes with it. Install and activate Kronos there. |
| Send the project to a collaborator | Their copy has the log up to that point. With Kronos and a key of their own, the time they add stays in their copy until the project comes back. |
| Swap the AU for the VST3, or the other way round | Your DAW treats them as two different plugins, so the new one starts empty. Back up from the old one and restore into the new one. |
| Move between macOS and Windows | A project that uses the VST3 keeps its log on either system. A backup file also works on both. |

## A template that starts clean
Add a fresh Kronos to your template and save the template straight away with the clock running. Every project made from it then begins counting as soon as it opens. The first row in the list shows the day you made the template with its few seconds.

## Keep one line of history
If you save numbered versions as you go, the newest version always holds the full log. Go back to an old version only to listen, and carry on working in the newest one so the hours stay together.

<!-- page -->

# Back up your log
A backup is a copy of the project's log in a small file ending in `.kronos`. Make one before you change plugin formats, hand a project over, rebuild a session or tidy up tracks.

<!-- figure:backup -->

## Save a backup
1. Open the menu and choose Back up.
2. 01 / Type a name, such as the project's name. The field starts as MY PROJECT and keeps what you type while the plugin stays loaded.
3. 02 / Check the file name and, beside it, the total and number of days going into the file.
4. 03 / Press Save backup, or press Return.
5. Wait for Backup saved. Show in folder opens the folder with the file selected, and Done closes the sheet.

A backup holds the whole log up to the second you save it, with the mode, theme and sort order.

## Where backups are kept
<!-- cols:70 -->
| System | Folder |
| macOS | `~/Library/Application Support/KronosTimeTracker/Backups` |
| Windows | `%APPDATA%\KronosTimeTracker\Backups` |

Backup files are ordinary files, so you can copy them to another drive or keep one beside its project.

Kronos swaps the characters `\ / * ? " < > | :` for underscores in the file name. If a backup with that name exists, Kronos asks before it does anything. Cancel takes you back to the name, and Overwrite replaces the old file.

<!-- page -->

# Restore a log
Restore replaces the log in the open project with the log from a backup. Use it to bring your hours into a rebuilt session, into a different plugin format, or back after a track was deleted.

## Choose a backup
1. Open the menu and choose Restore.
2. Pick a backup from the list. It shows the files in the backups folder, newest first, with their dates and totals.
3. Press Restore, or double-click the row. For a file kept somewhere else, press Browse and find it.

## Compare before you replace
<!-- figure:restore -->

01 / CURRENT is the log in the open project, with its total and days. 02 / FROM BACKUP is the log in the file you chose. 03 / Keep current closes the sheet and changes nothing. It is the button that is ready when the sheet opens. 04 / Replace log swaps the project's log for the backup.

Restore always asks before it replaces anything. Read the two totals first. If CURRENT is larger than FROM BACKUP, you are about to go back to an older log.

## What a restore changes
The whole log is replaced: the project total and every day in the list. The two logs are not added together. The mode, theme, sort order and Start or Pause state stored in the backup come along too. Save the project afterwards to keep the restored log.

> Kronos has no undo for a restore. Back up the current log first if you may want it again. It takes a few seconds and makes the swap safe to reverse.

<!-- page -->

# Themes, window size and keys
<!-- figure:light -->

## Light and dark
The button next to the status chip switches between the dark and light themes. The theme is saved with the project. Your last pick also becomes the theme every new Kronos opens in on this computer. Opening an older project shows that project's own theme and leaves your pick as it was.

## Resize the window
Drag the lower right corner to make Kronos larger or smaller. The window keeps its 4:3 shape and everything inside scales with it, from 400 by 300 up to 1200 by 900. It opens at 600 by 450.

## Keys
<!-- cols:138 -->
| Key or click | Result |
| Tab and Shift-Tab | Move to the next or previous control |
| Space or Return | Press the control that has focus |
| Escape | Close the menu or a sheet, or step back from a confirmation |
| Click outside the menu or a sheet | Close it and change nothing |

A mouse click on a Kronos button leaves the keyboard with your DAW, so Space keeps starting and stopping playback. Press Tab in the Kronos window to drive it from the keyboard. Some DAWs keep certain keys for themselves.

## Undo belongs to your DAW
Kronos has no undo of its own, so Command-Z and Ctrl-Z go to your DAW as usual. Start, Pause, the mode, the theme and the sort order each take one click to change back, and Restore asks before it replaces a log.

<!-- page -->

# Report a bug or an idea
Beta builds have one more item in the menu, Report a bug or idea. It is the quickest way to tell Jack.Lion Audio what went wrong or what you would like.

<!-- figure:report -->

## Send a report
1. 01 / Choose BUG or FEATURE REQUEST.
2. 02 / Write what happened and what you expected, or what you would like.
3. 03 / Leave the log attached for a bug. A feature request can go without it.
4. 04 / Press Send report. Your browser opens the Plugins portal. Sign in with your Jack.Lion account and press Authorize report.
5. Kronos waits up to ten minutes for your approval, sends the report once, and shows Sent. Thank you.

Nothing is sent until you approve it in the browser. If the approval runs out or the report can't be delivered, Kronos says so and keeps your words in the box so you can try again.

## What a report contains
A report holds a one-line summary, your words, the Kronos build and your system details. A bug report also carries the newest part of the beta log, up to 48 KB.

## Read the log before you send it
Show log displays exactly what would be attached. Export log saves the log as a text file and sends nothing. The next page lists what the log holds and what it leaves out.

<!-- page -->

# What leaves your computer
Kronos is a local tool. Your hours stay in your projects, on your drives. Three things can travel over the internet.

<!-- cols:118 -->
| What | When and where |
| Activation | When you press Activate, Kronos sends the key and a product-scoped computer identifier over HTTPS to the licence service. It stores the signed licence returned for that computer, not the key. |
| Update check | On window open, at most once a day on an activated copy. Sends the product, beta version, platform and channel. Turn it off in the menu. |
| Beta report | Only when you press Send report and approve it in your browser. It goes to Jack.Lion Audio and contains what the previous page lists. |

Kronos sends nothing else. Your project names, session dates, totals and audio never leave your computer through Kronos. The links in About Kronos open your web browser when you click them.

## What Kronos keeps on your computer
<!-- cols:118 -->
| What | Where |
| Time log, mode, theme and sort order | Inside each DAW project |
| Backups | `~/Library/Application Support/KronosTimeTracker/Backups` on macOS, `%APPDATA%\KronosTimeTracker\Backups` on Windows |
| Signed licence and the theme for new instances | `settings.xml` in `~/Library/Application Support/Jack.Lion/Kronos` on macOS, `%APPDATA%\Jack.Lion\Kronos` on Windows. Licence in the menu removes the local signed licence. Update preferences are stored alongside it in `settings-updates.xml`. |
| Beta log, in beta builds | `~/Library/Logs/Jack.Lion/Kronos` on macOS, `%APPDATA%\Jack.Lion\Kronos\Logs` on Windows |

In Auto mode, Kronos asks the operating system how long ago the last mouse or keyboard input happened. It gets a number of seconds and nothing more.

## What the beta log holds
A beta build keeps a short diagnostic log. It records the build, plugin format, host and operating system, and what happened in Kronos: opening and closing, starts, pauses, mode changes, backups, restores and reports. It never holds audio, project or backup names, file paths, your user or computer name, licence keys or certificates, your dates or totals, or the words you type. The log starts a new file at 1 MB and keeps one older file, and you can delete it at any time.

<!-- page -->

# When something looks wrong
<!-- cols:150 -->
| If you notice... | Try this |
| Kronos is missing in the DAW | Check that the format your DAW uses was installed, then rescan plugins. Look among audio effects, under Jack.Lion or Tools. Restart the DAW after installing. |
| The chip reads LOCKED | Kronos needs a licence key. Press Start, or choose Activate Kronos in the menu. See the next page. |
| The chip reads PAUSED after opening a project | The project was saved while paused. Press the middle of the dial. |
| The chip reads IDLE | Auto is waiting for activity. Click in your DAW, move the mouse or press play. If it stays IDLE while you edit, switch to MANUAL. |
| Time from the last session is missing | The project was closed without saving, or you opened an older version or a copy. Open the newest version. If the log is gone, restore a backup. |
| The total is much higher than expected | In Manual, Kronos counts until you pause, including breaks and projects left open. Use AUTO, or pause when you step away. |
| The total is lower than expected in Auto | Check the list on the page about where Auto needs a hand. MIDI playing, hardware control and separate-process hosts are the usual causes. |
| Two Kronos windows show different totals | Each Kronos keeps its own log. Keep one and remove the other after backing up the log you want. |
| A day is on the wrong date | Check the date, time and time zone on your computer. |
| The backup could not be saved | The message names the folder. Check that it exists, that you can write to it and that the disk has free space. |
| The restore list is empty | No backups are in the Kronos folder yet. Press Browse to pick a file from somewhere else. |
| A backup is marked Unreadable | The file is damaged or is a different kind of file. Choose another backup. Your current log is unchanged. |
| Space plays the DAW when you meant to press a button | Press Tab inside Kronos first so the keyboard moves into its window. |

## Security prompts when you install
If macOS blocks the installer, open System Settings, go to Privacy & Security and choose Open Anyway. On Windows, choose More info and then Run anyway on the SmartScreen panel. Do this only for an installer you downloaded from your Jack.Lion Library.

<!-- page -->

# Activation and licence problems
The line under the key field on the Activate Kronos sheet tells you what happened to a check. This table covers each message and the situations around them.

<!-- cols:150 -->
| What you see | What to do |
| Kronos keys start with KRONOS- and have 39 characters | The text in the field is not a whole Kronos key. Copy it again from your Library and paste all of it. |
| That key was not accepted | The licence service does not know this key as a current Kronos licence. Check in your Library that it is the Kronos key and that your access has not ended. |
| Kronos could not reach the licence server | Activation needs the internet the first time. Check your connection and try again. A firewall may show the request as coming from your DAW, because Kronos runs inside it. |
| The licence server gave an answer Kronos did not expect | Wait a few minutes and try again. If it keeps happening, write to support. |
| Kronos was working and now reads LOCKED | The signed licence has reached its end date, was removed from this computer, or is invalid for this machine. Check your Library, then enter the key again. |
| Kronos is missing from your Library | Beta testers accept their invitation first, using the link in the invitation email. Kronos then appears in the Library with its key. |
| An offline studio computer | Connect it once to activate. After that Kronos runs offline until the end date shown in Licence. |

## Your time is safe while you sort it out
An activation problem never removes time. Kronos stops counting until it has a valid key, and every project keeps the log it had. You can open projects, read totals and make backups in the meantime.

## When you contact support
Write to hello@jacklionaudio.com with your operating system, your DAW and its version, the plugin format, the Kronos version from About Kronos and the steps that led to the problem. A screenshot of the message helps. In a beta build, Report a bug or idea sends most of this for you.

> Keep your licence key private, and leave it out of screenshots and messages.

<!-- page -->

# Questions people ask
## Does Kronos change my sound?
No. It passes audio through unchanged and adds no latency.

## Does it count when its window is closed?
Yes. The clock runs for as long as the project is open and the chip would read TRACKING.

## Which track should it go on?
Any track that stays in the project. The master track or an empty utility track works well.

## Can I edit a day's time or add time by hand?
No. Kronos records what it counts and has no editing. You can replace the whole log with a backup.

## Can I add two logs together?
No. Restore replaces one log with another. If a project was split into two files, the totals stay separate.

## Is there one total for all my projects?
No. Each project has its own log and Kronos keeps no list of projects.

## Why does today show 00:00:00?
Kronos adds today's row as soon as the project loads. It fills in when counting begins.

## Does Auto count while I bounce or export?
It counts while the DAW reports that it is playing or recording. An offline export may or may not report that, depending on the DAW. Mouse and keyboard activity in the DAW counts either way.

## Can I automate Start and Pause?
No. Kronos's controls are not offered to your DAW for automation, so the clock answers only to the button on the dial.

## What happens to my time when the beta ends?
It stays in your projects. The chip reads LOCKED and Kronos stops counting until it has a valid key. Everything it has recorded stays on show.

## Does it use much processor power?
Very little. With the window closed Kronos does a small amount of work once a second. The open window animates only while the clock is counting.

<!-- page -->

# Keep this page nearby
## The window at a glance
<!-- cols:150 -->
| Control | What it does |
| Middle of the dial | Start or pause the clock |
| Sun or moon button | Switch theme |
| Menu, MODE row | MANUAL or AUTO |
| Menu, Back up and Restore | Save the log to a `.kronos` file, or replace the log from one |
| Menu, Licence | See the signed end date, or remove the local licence |
| Menu, Check for updates | Switch the quiet beta update check on or off |
| RECENT and LONGEST | Sort the session list |
| Lower right corner | Resize the window |
| Tab, then Space or Return | Move to a control and press it |
| Escape, or a click outside | Close the menu or a sheet |

## The rules Kronos counts by
- Manual counts from Start to Pause.
- Auto counts during playback and recording, and while the DAW is in front with mouse or keyboard input in the last five minutes.
- A gap of more than five minutes, such as sleep, is never counted.
- A session across midnight is split between the two days.
- Time is saved when your DAW saves the project.

## Help and credits
For help, write to hello@jacklionaudio.com. Product pages, your Library and current terms are at https://plugins.jacklionaudio.com/ and more about Jack.Lion Audio is at jacklionaudio.com. About Kronos in the menu shows your version and has three links: Website, More plugins and Instagram.

Kronos is made by Jacob Leone at Jack.Lion Audio. The V1 design is by Aznadel. The interface and this guide use the Source Sans 3 and JetBrains Mono typefaces under the SIL Open Font License.
