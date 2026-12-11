# Swing Speed (Holyland mod)

Faster melee swings and a faster refilling attack gauge.

A mod for [Holyland](https://github.com/Voicedrew11/holyland), the PC port of King's Field: The Ancient City. It needs
Holyland 0.4.0 or newer on Windows.

## Install

1. Download the zip from [Releases](../../releases/latest).
2. Unzip it into Holyland's `mods` folder, so that you have `mods/kf4-swing-speed/mod.json`.
3. It runs its own code, so it starts off: turn it on in the player menu (F1), **Mods**, and start Holyland again.

## Settings

- **Enabled**: on or off.
- **Swing Speed**: 1x (original), 1.25x, 1.5x (default), 1.75x, 2x, 2.5x, 3x. How fast the swing animation plays.
- **Gauge Recovery**: the same, and 4x. How fast the attack gauge refills, and the wait before it starts.

Changes to the settings take effect at once.

## How it works

`kf4-swing-speed/src/plugin.c` hooks two of the game's functions:

- `Player_SwingWeapon`: during a swing it runs extra times in the same game frame, so every frame's hit, sound and
  weapon magic checks still happen, only sooner.
- `Player_UpdateStatus`: the gauge's refill is scaled up and its wait counted down faster.

Bows are unchanged.

## Building

On Windows, in Git Bash, with a Holyland release unpacked (it has the compiler and the game's headers):

```sh
./build.sh "/c/path/to/holyland"
```

This also runs `test/test.c`, which checks the hooks against a stand-in for the game. GitHub Actions does the same on
every push, and a tag such as `v1.0.0` publishes the zip.

Made with the help of Claude.
