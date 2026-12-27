# Player guide

How to use the port after it is installed. Both games work the same way; the text says where they differ. Installing: [README](../README.md#install). Something does not work:
[Troubleshooting](troubleshooting.md).

Installing takes about 6 minutes for FlatOut and 9 minutes for FlatOut 2 on an M1 Pro. A busy Mac takes longer.

## Controls

A controller works as on the Xbox. Connect it before or while you play.

| Controller (Xbox / PlayStation) | In the game |
|---|---|
| Right trigger (R2) | throttle |
| Left trigger (L2) | brake, reverse |
| Left stick | steer; menus |
| D-pad | steer; menus |
| Right stick | not used (Layout #1) |
| A (Cross) | handbrake; select in menus |
| B (Circle) | nitro; back in menus |
| X (Square) | gear down |
| Y (Triangle) | gear up |
| RB (R1), the Xbox's Black button | look back |
| LB (L1), the Xbox's White button | reset car |
| Start (Options) | pause |
| Back (Share) | change camera |

This is FlatOut's own Layout #1. The guide uses the same names for FlatOut 2; they were not compared with its own controls screen.

The keyboard works when no controller is connected. You can change this under **Controls** in the settings menu.

| Key | In the game |
|---|---|
| W | throttle |
| S | brake, reverse |
| A, D | steer |
| Arrow keys | menus; left and right also steer |
| Space, Return or keypad Enter | handbrake; select |
| Left Shift, Esc or Backspace | nitro; back |
| E | gear up |
| Q | gear down |
| B | look back |
| R | reset car |
| C or Tab | change camera |
| P | pause |
| I, J, K, L | right stick (Layout #1 does not use it) |

**Change a key:** open **Controls** in the settings menu, choose the control, press Return, then press the new key. A stick
direction such as **Steer** has two keys: press the key for left (or down) first, then the one for right (or up). Esc stops; a key you already pressed stays changed.
If the new key is already in use, the two controls swap their keys. Key names are those of a US keyboard; on another keyboard the
key in the same place counts.

**Other keys:** **F11** switches full screen and **Cmd+Option+F** the FPS counter, for this run and while the settings menu is
closed. **Cmd+Q** quits.

## Settings menu

| | Controller | Keyboard and mouse |
|---|---|---|
| Open and close | **Back + Start** (Share + Options) | **F1** (**fn+F1** on a MacBook) or **Cmd+,** |
| Choose a section | up / down, then **A** | arrows, then Return, or the mouse |
| Choose a setting | up / down | arrows, or the mouse |
| Change it | left / right | arrows, or click the arrows |
| Go back to the sections | **B** or **LB** (L1) | Esc or Q |
| Jump to **Close Menu**, with **Exit Game** beside it | **RB** (R1) | E or Tab |
| Close | **B** on the sections | Esc on the sections |

The game gets no input while the menu is open. Opened while you race, the menu pauses the game with its own pause menu.
Continue there to drive on. The game is not paused during the countdown and outside a race.

The mouse pointer is hidden over the game and shows while the menu is open.

Under the list, each setting says what it does, what you will see and what to watch out for. Changes work at once, with
two exceptions: **HDR** needs a restart of the game, and **Frame Rate**, changed during a race, starts with the next race.

The choices rise from left to right; **Off** or the original stands first. Defaults are in **bold**.

| Section | Setting | Choices | What it does |
|---|---|---|---|
| Graphics | Display mode | Window, **Full Screen** | a window or the whole screen |
| Graphics | Resolution Scale | 1x, 1.5x, 2x, 2.5x, 3x, 4x, 5x, 6x, 7x, 8x; **best for your display** | more detail than the Xbox drew |
| Graphics | Aspect Ratio | **4:3**, 16:9, Screen | the shape of the picture. 16:9 and Screen show more of the track at the sides. Screen follows your main display, up to 16:9 |
| Graphics | Show FPS | **Off**, On | two numbers: frames each second, and the longest wait for a frame in milliseconds |
| Graphics | FPS Corner | **Top left**, Top right, Bottom left, Bottom right | where the numbers are |
| Graphics | FPS Size | Small, **Medium**, Large | how big the numbers are |
| Graphics | Anti-Aliasing | Off, **On** | smoother edges |
| Graphics | Anisotropic Filtering | Off, 2x, 4x, 8x, **16x** | sharper road far ahead |
| Graphics | Square Pixels | Off, **On** | a slightly sharper wide picture |
| Graphics | Gamma | **Original**, Modern, Warm | Modern is brighter; Warm is yellower and darker |
| Graphics | Bloom (FlatOut only) | **Off**, On | a soft glow around bright lights. FlatOut 2 draws its own |
| Graphics | Sharpening | **Off**, 25% to 100% | clearer outlines and small text, most at a low Resolution Scale |
| Graphics | Saturation | 0% to 200%, **100%** | how strong the colors are; 0% is black and white |
| Graphics | Warmth | -100 to +100, **+0** | above 0 the colors move towards orange, below 0 towards blue |
| Graphics | HDR | **Off**, On | experimental: the brightest parts shine brighter than white on an HDR (XDR) screen, white text and menus too. Restart the game |
| Sound | Master Volume | 0% to **100%**, in steps of 10 | the loudness of the whole game. The game's own sliders still work |
| Sound | Mute | **Off**, On | no sound; the volume you chose stays |
| Controls | Keyboard as Controller | Off, **Without a controller**, Always | when the keyboard plays the game. Always puts it after the connected controllers |
| Controls | Test controller and keys | Start test | shows what each button and key does. To end it, hold **B** for a second or press Esc |
| Controls | Keyboard keys | Reset to default | puts every key back |
| Tweaks | Frame Rate | **30 (Original)**, 60 | 60 pictures a second, in races and menus. It changes the races a little, see below |
| Other | Game files | Open | opens the folder in Finder, behind the game |
| Other | Saves | Open | opens your saves in Finder, behind the game |
| Other | Logs | Open | opens the logs in Finder, behind the game |
| Other | About | | version and credits |
| Other | All settings | Reset to default | puts every setting and key of this menu back. The game's own options stay |

**A Frame Rate of 60 changes the races a little.** The physics keep their own small time steps. But the games draw some random numbers
once for each picture, so crashes, flying parts and the cars' places come out differently.

## Picture and speed

**Resolution Scale** draws the game with more detail than the original. Until you choose a step yourself, each start picks
the best one for your display. A step you choose is kept. Above the best step you gain little, and
a slower Mac can lose speed. The sizes below are for the 4:3 picture.

| Scale | Picture size | Good for |
|---|---|---|
| 1x (original) | 640×480 | the Xbox's look |
| 1.5x | 960×720 | |
| 2x | 1280×960 | 60 fps on an M1 Pro |
| 2.5x | 1600×1200 | a 1080p display |
| 3x | 1920×1440 | a 1440p display |
| 4x | 2560×1920 | a 13" MacBook Air |
| 5x | 3200×2400 | a 16" MacBook Pro |
| 6x | 3840×2880 | a 5K display |
| 7x | 4480×3360 | |
| 8x | 5120×3840 | a 6K or 8K display |

**Measured speed**, in frames a second, on a MacBook Pro with an M1 Pro, in one test race of each game:

| Resolution Scale | FlatOut | FlatOut 2 | FlatOut, 60 fps | FlatOut 2, 60 fps |
|---|---|---|---|---|
| 1x | 30 | 30 | 60 | not measured |
| 2x | 30 | 30 | 60 | 60 |
| 4x | 30 | 30 | 59.5 | 59.8 |
| 8x | 30 | 29.8 | 58.4 | 53.3: the whole game runs about 14 % slower |

In these races FlatOut 2 used about 0.3 GB of memory. The memory of FlatOut was not measured. Other Macs were not measured.

The races are paced by frames, as on the Xbox. A Mac that cannot draw a frame in time runs the whole game slower.

### Picture shapes compared

**4:3** is the Xbox's own picture. **16:9** and **Screen** keep its full height and show more of the track at the sides. In a race
the speed, map and position move to the edges of the screen. Menus, the pause menu and results keep their 4:3 shape in the
middle; in FlatOut 2 the picture behind the menus is wide. Movies stay 4:3.

Our test races came out exactly as at 4:3. For that, dust and sparks at the outer sides of a wide picture are not drawn in
FlatOut.

![The same place in 4:3](screenshots/flatout/compare-picture-4x3.webp)

![The same place in 16:9, with more of the track at the sides](screenshots/flatout/compare-picture-16x9.webp)

## Saving and quitting

The games save as they did on the Xbox: in their menus (profiles and Career). To quit, choose **Exit Game** in the settings
menu and confirm, press **Cmd+Q** or close the window. Progress after your last save is lost.

## Files and folders

Each game has its own folder: `~/Library/Application Support/FlatOut/` and `~/Library/Application Support/FlatOut 2/`, unless
you chose other places in the installer. In Finder: **Go > Go to Folder**. The settings menu opens some of these folders too (**Other**).

| Folder | What is inside |
|---|---|
| `saves/` | your saves. Copy this folder to back them up |
| `player/` | `settings.ini`, the choices of the settings menu |
| `game/` | the files from your disc |
| `logs/` | logs of the game (the last one and the five before it) and of the installer |
| `cache/` | prepared graphics, made again when missing |
| `install.json`, `paths.ini` | the installer's notes: what it installed and where. Do not change them |

## Update and remove

One installer serves both games. It lists the installed games, each with its own **Rebuild** and **Remove…**. What you do
to one game does not touch the other. To add the second game, open the installer again, click **Install another
game…** and drop its disc image.

**Update:** download the new installer, open it and click **Rebuild** beside each game. It does not ask for the disc again. Saves and settings
stay.

**Update from 0.1.0 or 0.1.1:** a Resolution Scale of 2x is not kept, because those versions stored it without your choice. Choose it again if you like it.

**Remove:** open the installer, click **Remove…** beside the game and confirm with **Remove**. Your saves and settings stay, unless you tick
**Also delete my saves and settings**.

After installing you can delete the `.dmg` file and the installer. Download the installer again to update or remove the game.
Keep your disc image in a safe place: you need it again if the game's files get lost or damaged.

![The installer's first window, asking for a disc image](screenshots/flatout/08-installer-choose.webp)
