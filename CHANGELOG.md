# Changelog

## 0.1.0 (in progress, not released)

### FlatOut
- Boots to the title menu with the intro movies (video overlay, real-speed audio), menus, profiles, the car dealer and
  Career races.
- Step lock on by default: the game's timers follow its own frames at the Xbox's 2 vblanks a frame (30 fps), so races
  run at the Xbox's speed and are bit-identical whatever the Mac's speed or the resolution scale (seeded proof runs).
- The settings menu pauses a race with the game's own pause menu.
- Runtime and lifter fixes found on the way (all with tests): cpuid, fcmov, NaN compares, lahf after fcomi, flag joins of
  different widths, lock xadd, jump tables with a null slot 0, viewport transform constants, the colour clear value in
  16-bit surfaces, the movie overlay, thread exit codes, setjmp slots, small commits on 16 KB pages, the APU clock gap.

### Repo
- One repo for FlatOut and FlatOut 2: shared engine, per-game folders (`games/<id>/`), a multi-game installer
  (`installer/installer.json` schema 2, the probe tells the games apart).
