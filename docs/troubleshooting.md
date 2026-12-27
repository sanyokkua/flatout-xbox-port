# Troubleshooting

## Installing

| Problem | What to do |
|---|---|
| macOS says the installer cannot be opened | Allow it once: see [macOS blocks the installer](#macos-blocks-the-installer) |
| macOS says the file is damaged | Delete it and download it again from [Releases](https://github.com/sanyokkua/flatout-xbox-port/releases/latest) |
| Command Line Tools are missing | Open Terminal, type `xcode-select --install`, wait until it finishes, press **Try again** in the installer |
| The installer refuses your disc image | It must be the USA Xbox disc of FlatOut or the USA/Europe Xbox disc of FlatOut 2, as `.iso`, `.xiso`, `.bin`, `.cue`, or a folder copied from the disc: see "Supported discs" for [FlatOut](games/flatout.md#supported-discs) and [FlatOut 2](games/flatout2.md#supported-discs) |
| Not enough disk space | Free the amount the installer asks for. Part of it is needed only while installing |
| The installer says the game is running | Quit the game first, then try again |
| The installation stops with an error | Try once more. If it stops again, report it with the installer's log (below) |

### macOS blocks the installer

The installer is not checked by Apple, so macOS blocks it the first time. Do this only with a file from this project's
[Releases](https://github.com/sanyokkua/flatout-xbox-port/releases/latest) page. The picture is an example: your installer has another name.

1. Open the installer once and close the message with **Done**.
2. Open **System Settings > Privacy & Security** and scroll down to **Security**. Click **Open Anyway** next to the installer's name.

   <img src="screenshots/macos/1-privacy-and-security.webp" width="480" alt="The Security section of Privacy & Security, with Open Anyway next to the blocked installer">

3. macOS asks once more. Click **Open Anyway**.

   <img src="screenshots/macos/2-open-anyway.webp" width="260" alt="macOS asks whether to open the installer, with the buttons Open Anyway and Done">

4. Confirm with Touch ID or your Mac password. The installer opens, and macOS does not ask for this copy again.

   <img src="screenshots/macos/3-touch-id-or-password.webp" width="260" alt="macOS asks for Touch ID or an administrator's password">

You do not need to change **Allow applications from**.

## Playing

| Problem | What to do |
|---|---|
| The game runs slowly | Lower **Resolution Scale** in the settings menu |
| The controller does nothing | Check it in the settings menu: **Controls > Test controller and keys** |
| The settings menu does not open with F1 | On a MacBook press **fn+F1**, or use **Cmd+,** |
| A setting made things worse | **Other > All settings > Reset to default** |
| The first start after an update takes longer | Nothing to do. The graphics are prepared again |

## Known issues

| What you see | When | What to do |
|---|---|---|
| Online play and System Link (play over a local network) do not work | Always | Nothing to do. The port is offline |
| The picture drops frames, or the game runs slow | High Resolution Scale, most with 60 fps | Choose a lower scale; 2x was steady at 60 on an M1 Pro |
| Races come out a little different | **Frame Rate** is 60 | Set it to 30 for the Xbox's own behaviour |
| The loading bar jumps and closes before it is full | FlatOut | Nothing to do. The game moves it by time, and a Mac loads faster than an Xbox |
| No echo effect in the sound | Always | Nothing to do. The Xbox's reverb is not there yet |
| No dust or sparks at the outer sides | FlatOut with **Aspect Ratio** 16:9 or Screen | Nothing to do. They are left out so that the race stays the same as at 4:3 |
| A large black shape for one frame | FlatOut, seen once at a race start | Cause unknown. Please report it if you see it |
| The game stops at a loading screen | FlatOut 2, seen once after many stunts | Quit with **Cmd+Q** and start again. Cause unknown; please send the log |
| Cars look very bright on their sunny side | FlatOut 2 | It is how the game lights them, as far as the code shows. Not compared with a real Xbox |
| Button pictures show Xbox buttons | With any controller | Use the table in the [Player guide](player-guide.md#controls) |
| The menu does not pause the game | Outside a race | Nothing to do |

**Not tested:** other Macs than an M1 Pro; external displays; displays wider than 16:9; split-screen races; controllers other than
a PlayStation 4 one, two controllers at once and unplugging one during play; FlatOut 2's own controls screen against the table in the Player guide.

## Logs and reports

1. Write down what you did, what you expected and what happened.
2. Open the logs: settings menu, **Other > Logs**. If the game does not start, open the `logs` folder in Finder
   ([where it is](player-guide.md#files-and-folders)). If an installation failed, click **Show log** in the installer. The game's last log is `flatout.log` or `flatout2.log`; the files ending in `.1` to `.5` are the ones before it. The installer writes a file named
   `install-` with the date.
3. Open an [issue](https://github.com/sanyokkua/flatout-xbox-port/issues) with the game, the port's version, your Mac, the macOS
   version, a screenshot and the log.

Read the log before you attach it: it can contain folder names of your Mac. Never attach game files.
