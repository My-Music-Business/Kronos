# Kronos User Guide

A session clock for your DAW.

Kronos records the time you spend in a project. Put it on a track, choose how the clock should run, and compare today with the rest of the project.

## Start tracking

1. Open a project and add Kronos as an audio effect on a track you’ll keep in the session. Use AU or VST3 on macOS, or VST3 on Windows.
2. Open Kronos. If the status reads **PAUSED**, click the centre of the dial to start. **TRACKING** means the clock is counting.
3. Work for a minute and watch **PROJECT TIME** and **TODAY** advance. Click the dial again to pause when you’re done, then save the project.

![Kronos dark interface with the clock running](./manual_screenshots/Kronos%20Tracking.png)

**A good starting setup.** Use one instance on a track you’ll keep, then save the project with Kronos on it. Start in Manual until you’ve seen what your host reports in Auto.

## Choose Manual or Auto

Open the menu and choose **MANUAL** or **AUTO**. The choice is saved with your project. New projects use Manual.

- **Manual** counts whenever tracking is on. Use it for uninterrupted studio blocks, MIDI practice with the transport stopped, or work split across several apps. Pause the dial when you take a break.
- **Auto** counts while your host is playing or recording, or while the DAW is in front and there has been mouse or keyboard input within the past five minutes. **IDLE** means the clock is armed and waiting for activity. Click the dial to pause even in Auto.

![Kronos menu and tracking mode](./manual_screenshots/Kronos%20Auto%20Menu.png)

**Try it.** Put Kronos in Auto, stop playback and leave the DAW. Check that the status changes to Idle. Return to the DAW and move the mouse. Check that tracking resumes.

**When to use Manual.** Playing only a MIDI controller with the transport stopped can look idle. A host that runs plugins in a separate process can also make foreground detection unreliable. Playback can still count in those hosts.

## Read the clock

![Project time readout and daily session list](./manual_screenshots/Kronos%20Tracking.png)

- **Dial.** The outer arc marks progress through the current minute. The inner arc marks progress through the current hour. The centre starts or pauses tracking.
- **Project time.** All time recorded in this project.
- **This run.** Time counted since you last started tracking.
- **Today.** Time recorded today. After midnight, new tracked time belongs to the new day.
- **Daily avg and Longest day.** The average across days with tracked time, and the largest daily total.
- **Sessions.** Choose **RECENT** for newest first or **LONGEST** for most time first. The bars are relative to your longest day. Scroll to see more days.

The header also switches between light and dark. Drag a corner to resize the window while keeping its 4:3 shape.

## Back up and restore

Your DAW project normally saves the plugin state. A **.kronos** backup is a separate copy of your time log for archiving or restoring it.

1. Choose **Back up** in the menu. Enter a name and check the proposed filename.
2. Save. Wait for the confirmation before closing. If the file exists, confirm replacement only when you intend to overwrite that backup.
3. To recover a log, choose **Restore**. Pick a backup or use **Browse** to find it elsewhere. Compare the backup with the current log first.

![Compare the backup with the current log before choosing Replace log](./manual_screenshots/Kronos%20Restore.png)

**Keep current** is selected by default. **Replace log** changes the current project’s tracking log. Make a separate backup of that project before replacing its log.

- **macOS backups** `~/Library/Application Support/KronosTimeTracker/Backups`
- **Windows backups** `%APPDATA%\KronosTimeTracker\Backups`

## Install on macOS or Windows

**macOS.** Run the installer and select AU, VST3 or both. Use AU in a host that expects Audio Units. Use VST3 when your host and project use VST3. Restart the DAW or rescan its plugins before opening a session.

- **AU** `/Library/Audio/Plug-Ins/Components`
- **VST3** `/Library/Audio/Plug-Ins/VST3`
- A per-user install uses the same paths under `~/Library`.

**Windows.** Run Setup and choose VST3. The installer also offers the Standalone application. Use the standard VST3 location unless the installer and your DAW are configured for a different folder.

- **VST3** `C:\Program Files\Common Files\VST3`

**Updating an existing session.** Keep the same plugin format as the saved project. Back up the time log before changing builds, including when moving between machines.

## Troubleshoot

- **Kronos is missing.** Confirm that your version of the DAW supports the installed format. Check its plugin folders and scan again. If an OS warning appears, confirm you have the intended installer from Jack.Lion Audio before continuing.
- **The clock is idle.** Check the status chip, the mode and the host transport. In Auto, try clicking in the DAW or starting playback. Switch to Manual if the host’s foreground signal is unreliable.
- **The total didn’t come back.** Check that the project was saved with Kronos on the track. Look for a .kronos backup, then compare it before restoring.
- **The backup failed.** Check free space and write access. Save under a different filename and wait for confirmation.

For help, include your Kronos version from **About Kronos**, OS, DAW, plugin format and the steps that led to the problem. [Jack.Lion Audio](https://jacklionaudio.com)

Kronos by Jacob Leone (Jack.Lion). Original interface design by [Aznadel](https://linktr.ee/aznadel).
