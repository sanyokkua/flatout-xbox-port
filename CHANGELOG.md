# Changelog

## 0.1.0 (in progress, not released)

### FlatOut
- Boots to the title menu with the intro movies (video overlay, real-speed audio), menus, profiles, the car dealer and
  Career races.
- Step lock on by default: the game's timers follow its own frames at the Xbox's 2 vblanks a frame (30 fps), so races
  run at the Xbox's speed and are bit-identical whatever the Mac's speed or the resolution scale (seeded proof runs).
- The settings menu pauses a race with the game's own pause menu.
- Saves work: profiles and options are written and read back (the kernel refused file writes from the game's high
  heap, so a profile came back "damaged").
- Picture 16:9 and Screen (experimental, off by default): a wider view, the HUD and menus keep their 4:3 shape; races
  stay identical to 4:3 (the particle cull keeps the 4:3 view, because it steers the game's random numbers).
- 60 fps (Tweaks, off by default): the races keep the game's real speed; they come out a little differently than at
  30 (random events), which the setting's help says.
- Effects: Bloom + AO removed (in NFS Underground 2 it shaded flat road in hard bands).
- Options > Audio: the volume sliders (and every other Options value) can be changed again; the game's settings
  writer was missing from the recompiled code.
- Sound: music and effects played as noise (the sound chip read the wrong memory for buffers in the game's heap);
  now clean.
- Settings table test (the kit's order and help rules); settings audit started (`docs/settings-audit.md`).
- The DMG builds and passes the no-game-code check; headless install, rebuild, remove, stop and wrong-disc checks pass.
- Runtime and lifter fixes found on the way (all with tests): cpuid, fcmov, NaN compares, lahf after fcomi, flag joins of
  different widths, lock xadd, jump tables with a null slot 0, viewport transform constants, the colour clear value in
  16-bit surfaces, the movie overlay, thread exit codes, setjmp slots, small commits on 16 KB pages, the APU clock gap.

### Repo
- One repo for FlatOut and FlatOut 2: shared engine, per-game folders (`games/<id>/`), a multi-game installer
  (`installer/installer.json` schema 2, the probe tells the games apart).
