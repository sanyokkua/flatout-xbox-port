# Changelog

## 0.1.4 (2026-12-27)

This update adds settings for the picture and the sound to both games. It also fixes a stop on a black screen during movies in FlatOut. The games play as in 0.1.3.

### All games

- **Settings.** New: **Sharpening**, **Saturation**, **Warmth** and **Mute**. The picture and the sound stay as they were until you change them.
- **Settings.** New: **HDR**, for screens that can show it. It is experimental and off.
- **Settings.** Changed: some settings have new names. **Picture** is now **Aspect Ratio**, **60 fps** is **Frame Rate**. What you chose stays.
- **Installer.** Fixed: if the new app cannot be copied completely, for example because the disk is full, the old app comes back.
- **Technical.** Changed: parts of the engine are written again, and the port uses the newest shared code of the porting kit.
- **Technical.** Changed: the project is now under the MIT license, except xemu's sound chip files (LGPL-2.1-or-later).

### FlatOut

- **Game.** Fixed: the game could stop on a black screen in a movie.
- **Settings.** Changed: **Effects** is now **Bloom**. What you chose stays.

### Good to know

- The first start after the update prepares the graphics again and can take a little longer.

## 0.1.3 (2026-12-24)

For FlatOut and FlatOut 2.

### Fixes

- Enter is only the A button now; it also pressed Start and could open the pause menu. Start is P. Keys you changed stay.
- Changing Picture takes effect at once, in menus and in races.
- A settings change that could not be saved is tried again when you quit.

### Improvements

- Installer: Rebuild and Remove in a copied install no longer touch the files of the original.

### Technical changes

- The engine, settings menu, installer and tools now come from one shared code base (porting-kit), the same in all Xbox ports.
- The game's code is translated by the newer translator, which follows the Xbox processor more exactly.
- The game's memory is laid out the same way at every start.

Already installed? Open the new installer and choose **Rebuild**: it does not ask for the disc again. Your saves and settings stay.

## 0.1.2 (2026-12-21)

Engine fixes from the Harry Potter ports, and the settings menu of every Xbox port.

Installed 0.1.0 or 0.1.1? Open the new installer and choose **Rebuild** for each game: it does not ask for the disc again,
and your saves and settings stay (see Resolution Scale below for the one exception).

### Settings menu, window and installer (the same as in the other Xbox ports, 2026-12-21)

- Resolution Scale starts at the best step for your display (the smallest that fills its height at the default 4:3
  picture: 5x on a 16" MacBook Pro, 3x on a 1440p monitor, 2.5x on a 1080p one, 2x when the display is unknown), never
  above the highest step that held 30 fps in a race on an M1 Pro (in both games every step did, up to 8x), until you
  choose one. A step you chose is kept. Each choice shows its size and tier ("4x  2560×1920  2K"), and the help names
  the chosen picture ("5x = 3200×2400 (4K UHD 2160p)") and the best step for the display the window is on.
- Upgrading from 0.1.0 or 0.1.1: those versions wrote every setting as soon as you changed any one, so a saved 2x is
  most often the old fixed default. The installer leaves that one value out once (the game then starts at the
  display's step); any other scale you chose, and every other setting, stays. The old file is kept as
  `player/settings-0.1.ini`.
- The mouse pointer is hidden over the game at once, also when the mouse does not move: before, it could stay in the
  middle of the screen after the start or after switching to full screen until the mouse moved. It shows only while the
  settings menu is open, and is hidden again after Cmd+Tab back and window size changes.
- The game window is titled "FlatOut" or "FlatOut 2" (was "NV2A (Metal)").
- The settings menu's shared code is the Harry Potter ports': a controller seen twice by SDL is opened and closed once,
  long choices are drawn smaller instead of cut, Reset all settings asks the display again.
- `settings.ini` keeps only the settings you changed: before, quitting wrote every row, so the first-run Resolution
  Scale was stored as if chosen and no longer followed the display (a new Mac or monitor). A setting set back to its
  default is removed from the file. The first-run step follows the Picture you chose (16:9 can need a lower step).
- Resolution Scale's sizes match what is drawn: with Picture 16:9 or Screen and Square Pixels on, the width of the
  square grid ("3x  2560×1440" at 16:9, was "1920×1440").
- The pointer is hidden only while it is over the game's picture, not over the menu bar or another window.
- Installer: the last step (Finish) cannot be stopped half way; it refuses while the game being replaced is running
  ("Quit FlatOut first ..."), and waits for it at the end of the build. FlatOut 2 running does not hold up a FlatOut
  install. If the one-time settings change from 0.1.0/0.1.1 fails, the next Rebuild does it (before, never).

### Engine fixes

Shared engine fixes brought over from the Harry Potter and the Sorcerer's Stone port (hp1-xbox-port), for both games.
No change to the races: seeded replays of a session from boot to a Career race are identical on this version and on
0.1.1 (FlatOut up to tick 926, FlatOut 2 up to tick 1221).

- Fewer stalls: a deferred call queued by an interrupt runs when the interrupt returns; the USB pad driver gets its
  transfer pass at once; a thread woken by an event gets the guest lock first; the dispatcher reads the clock less often.
- Recompiler: div/idiv, shifts, rotates, mul/imul and movsx corner cases follow the x86 rules (unit tests for each); the
  guest registers sit in one per-thread block (a faster thread-local access); a build lifts again when the register
  layout changed or a lift stopped half way.
- Kernel: KeTickCount never goes back; a Mach port leak in GlobalMemoryStatusEx is gone; GPU semaphore and APU counters
  are atomic; the event hand-off holds a reference on the event.
- Picture: PROJECT3D texture stages divide by q, bump-environment stages and signed texture channels are emulated
  (what fixed the lake in the Harry Potter port). Neither game used them in the sessions checked (see
  PORTING-flatout.md).
- From the Harry Potter port's engine review (2026-12-21): the recompiler keeps the flags before a shift or rotate by
  CL whose count is 0 (no such code in either game: the translated code is unchanged), KeTickCount uses 64-bit samples,
  more Xbox texture formats are decoded (0x3A-0x3C, G8B8, R6G5B5), the event hand-off and the GPU semaphore check are
  tighter, and the hitch profiler judges each frame against the game's frame period.
- Tools: `tools/record_play.sh` records a whole play session (boot, menus, races) and replays it with a live compare;
  it stands beside `tools/record_race.sh`. FlatOut's seeded race now starts its clock and random numbers at the first race
  frame, as FlatOut 2 does. `RECOMP_HITCH_PROF` and `tools/hitch_report.py` show where each thread was when a frame
  was late.

## 0.1.1 (2026-12-20)

Smoother in busy scenes.

A patch release for FlatOut and FlatOut 2. Installed 0.1.0? Open the new installer and choose **Rebuild** for each game:
it does not ask for the disc again, and your saves and settings stay.

- Smoother in busy scenes: the part that prepares each draw for the Mac's GPU does less work per vertex. Same picture,
  same game. (Measured in the FlatOut menu: that thread's CPU use went from 21 % to 15 %.)
- Nothing else changed: both games boot and draw the same frames as in 0.1.0. Play-tested on 2026-12-20:
  no issues.

## 0.1.0 (2026-12-19)

FlatOut and FlatOut 2.

The first release: FlatOut and FlatOut 2 (both original Xbox), one installer for both. Both games were play-tested with a controller (FlatOut six rounds, FlatOut 2 seven, 2026-12-17 to 2026-12-19), with no open faults at
release.

### FlatOut
- Boots to the title menu with the intro movies (video overlay, real-speed audio), menus, profiles, the car dealer and
  Career races.
- Step lock on by default: the game's timers follow its own frames at the Xbox's 2 vblanks a frame (30 fps), so races
  run at the Xbox's speed and are bit-identical whatever the Mac's speed or the resolution scale (seeded proof runs).
- The settings menu pauses a race with the game's own pause menu.
- Saves work: profiles and options are written and read back (the kernel refused file writes from the game's high
  heap, so a profile came back "damaged").
- Picture 16:9 and Screen (4:3 by default): a wider view; in a race the HUD goes to the screen's edges, menus keep their
  4:3 shape; races stay identical to 4:3 (the particle cull keeps the 4:3 view, because it steers the game's random
  numbers).
- Square Pixels row (on by default, as before the row): races identical with it off.
- No Detail Distance row: pushing the game's own detail steps 4 times further showed nothing (measured).
- 60 fps (Tweaks, off by default): the races keep the game's real speed; they come out a little differently than at
  30 (random events), which the setting's help says.
- Effects: Bloom + AO removed (in NFS Underground 2 it shaded flat road in hard bands).
- Options > Audio: the volume sliders (and every other Options value) can be changed again; the game's settings
  writer was missing from the recompiled code.
- Sound: music and effects played as noise (the sound chip read the wrong memory for buffers in the game's heap);
  now clean.
- Settings table test (the kit's order and help rules); settings audit started (`docs/settings-audit-flatout.md`).
- The DMG builds and passes the no-game-code check; headless install, rebuild, remove, stop and wrong-disc checks pass.
- Runtime and lifter fixes found on the way (all with tests): cpuid, fcmov, NaN compares, lahf after fcomi, flag joins of
  different widths, lock xadd, jump tables with a null slot 0, viewport transform constants, the colour clear value in
  16-bit surfaces, the movie overlay, thread exit codes, setjmp slots, small commits on 16 KB pages, the APU clock gap.
- Shared fixes found while porting FlatOut 2 are in FlatOut too. The relift with the recompiler fixes (a zero-flag join
  that read a register after it was overwritten, `fprem` status, `fxtract`) left FlatOut's seeded race identical over
  3,009 race batches. The later shared fixes (render targets whose memory the game reuses, per-thread interrupt level,
  the wide view joining a 2D widget's pieces) are in the FlatOut build as well.
- Sound chip: a looping sound played its last sample on every lap only when the loop length fit the read blocks; a loop
  32k+1 samples long lost one sample each lap (`engine/tests/test_apu_loop_end.c`). Not expected to be the engine sound
  below; unverified in the game.
- From the NFS Underground backports (2026-12-19): the settings menu stops a held direction when Back, LB or RB
  changes the zone; a refused dashboard launch marks its launch page "no launch data" (a zeroed page reads as a title
  launch); `RECOMP_DASHBOARD_LAUNCH=exit` for a title that tears itself down before the hand-off (NFSU2; FlatOut keeps
  the refusal); the lifter declares the carry for fcmov after an `add`; publish_check fails when it cannot list files.
  FlatOut 2's Xbox Live check passes again on the new build.
- Sound (both games): the stereo mix follows the Xbox's (no subwoofer channel, the reverb send not played dry, the 3D
  channels at the crosstalk filter's level); the output limiter is linear up to 80 % of full scale (was a -6 dBFS
  curve over everything); voice volume changes are smoothed over each audio frame; Hermite resampling. FlatOut's race
  engines no longer fill the output to full scale. Races unchanged (seeded replays identical in both games). Heard
  on 2026-12-19. `docs/PORTING-flatout.md`, "Engine sound: cause and fix".
- Six play tests (2026-12-17 to 2026-12-19); README screenshots from the fifth.

### Settings menu (both games)
- Three parts with a frame on the active one: sections, the section's settings, the Exit Game / Close Menu buttons.
  LB (Q) jumps to the sections, RB (E, Tab) to Exit / Close, Back goes one level up and then closes.
- The mouse pointer is hidden over the game and shows only while the menu is open.

### Repo
- One repo for FlatOut and FlatOut 2: shared engine, per-game folders (`games/<id>/`), a multi-game installer
  (`installer/installer.json` schema 2, the probe tells the games apart). Both games install side by side; Remove and
  Rebuild act on one game only.
- Shared settings rows (`games/common/engine_rows.inc`) and one settings-table test for every game.
- The porting kit's newer installer texts and test fixes; `publish_check.sh` refuses game data files (`.bfs`, `.fsb`).

### Both games
- Xbox Live no longer closes the app. The games' "create a new Xbox Live account, return to the Xbox Dashboard?" YES
  asked the kernel to reboot into the dashboard, and the port quit. A dashboard launch for anything but its main menu
  or an error now returns to the game with a failure (there is no dashboard and no network), and the game stays on its
  sign-in screen. Quitting still quits. Shared kernel (`launch_policy.h`, unit test); checked in FlatOut 2 and FlatOut.
- FlatOut's System Link shows the game's own "system link cable might be disconnected" message (no change needed).

### FlatOut 2
- README: status, screenshots, requirements and known issues; screenshots from play test 6.

- Boots to the main menu with its four intro movies, menus, profiles, Career and races; saves work.
- Lift fixes (with tests): a `push ecx; push edi` start counts as a function start; a lone `int3` is padding only when
  it lines up the next function on 16 bytes. 25 functions reached only through pointers, Lua tables or callbacks are
  seeded (the Lua Settings reader and writer among them, so Options values change).
- The movie loader no longer waits forever: a full movie buffer counts as ready (reads finish at once here).
- Step lock on by default (the Xbox's 30 fps), seeded races replay identically; races recorded with
  `tools/record_race.sh` replay exactly (two recorded races, 14,513 and 11,540 race steps).
- The settings menu pauses a race with the game's own pause menu.
- Picture 4:3 / 16:9 / Screen (Hor+): the game's own 16:9 mode crops the top and bottom, so the port draws 4:3 and
  widens it; the race HUD at the edges; races identical to 4:3.
- Brightness as on the Xbox: the game's own screen curve (gamma ramp) is applied when a frame is shown; the picture was
  too bright and cold without it.
- 60 fps (Tweaks, off by default): 100 % speed, the race differs from 30 (stated in its help).
- Settings audit: every row replay-proven identical (`docs/settings-audit-flatout2.md`); no Effects row (the game draws
  its own bloom), no Detail Distance or Reflections rows (nothing to show).
- Stunts no longer hang at the launch: a recompiler bug in the game's bit-stream reader (a zero-flag test read a
  register after it was overwritten) lost a byte of each replayed value, a rotation became NaN and the physics looped
  forever. Fixed in the shared recompiler with a test; FlatOut is relifted with it too. Also fixed on the way: `fprem`
  status, `fxtract`, `fscale` (x87).
- The race map's road follows its arrows at 16:9 and Screen (it stayed in the 4:3 place).
- The gender-select outlines sit on the drivers at 16:9 and Screen.
- 16:9 and Screen: the music popup's text stays on its plate, the opponent health bar stays with its portrait and
  name, the START RACE panel stays whole, and the Career popup's frame no longer shows black bars beside it. The wide
  view now joins a widget's pieces over the whole frame (the game draws them in separate batches) and places them as
  one (shared code, FlatOut checked too).
- The menus after a stunt no longer show white and grey blocks: the renderer let go of render targets whose memory
  the game reused (shared renderer).
- Interrupt level and "DPC running" are per-thread state (they were read as memory): the sound library raised and
  lowered the level wrongly inside interrupt routines. Two more branches that compiled as never taken are fixed. The
  race-load hang after stunts did not come back in scripted runs; not proven fixed.
- Play test 6 (2026-12-19, recording): Career, upgrade shop, three races, High Jump, a derby; no glitch seen
  apart from the Xbox Live close above.
