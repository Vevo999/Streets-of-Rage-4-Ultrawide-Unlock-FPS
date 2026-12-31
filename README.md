![Streets of Rage 4 Ultrawide + Unlock FPS: the mod title in a comic-style burst](assets/cover.jpg)

# Streets of Rage 4 Ultrawide + Unlock FPS

**English** | [Português](README.pt-BR.md)

A mod that makes Streets of Rage 4 fill ultrawide screens (21:9, 32:9 and others) and draws one picture per monitor refresh, at the game's original speed.

## ⬇️ Download: choose your version

| Your screen | Version | Download |
| --- | --- | --- |
| **21:9, 32:9 or wider** (2560x1080, 3440x1440, 5120x1440) | **Ultrawide + Unlock FPS** | **[Download FNA3D.dll](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/FNA3D.dll)** |
| **16:9** (1920x1080, 2560x1440, 3840x2160) | **Unlock FPS only** | **[Download FNA3D.dll](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/fps-only/FNA3D.dll)** |

Both are for the Steam version on Windows and install the same way, in [4 steps](#install). Install only one: the two files have the same name.

> **Status of the ultrawide version (v11):** new, and checked only in simulations outside the game so far. An earlier version (v9) was played on one real PC, on Windows, at 3440x1440 (21:9) and 240 Hz, and the levels ran at 240 FPS at normal speed. Other ratios, other refresh rates, a full playthrough, online play and Linux/Steam Deck have not been tested in the real game.
>
> **Status of the FPS-only version (v2):** checked only in simulations from 60 to 240 Hz. **Not yet played in the real game.** It uses the same FPS code as the ultrawide version.
>
> **Previous versions:** [ultrawide v9](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/previous/v9/FNA3D.dll) and [v8b](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/previous/FNA3D.dll), both played on the real PC above, and [FPS only v1](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/previous/fps-only/FNA3D.dll).

### What is new in v11 (ultrawide)

- **Giant health bar fixed:** in levels, the mod itself made the HUD too big on wide screens (twice the size on 32:9, about a third bigger on 21:9) and pushed the boss bar off the bottom. It now has the original size. v10 did not fix this: its notes wrongly blamed other edits of `SOR4.exe`.
- **HUD Size program:** choose the size and the position of the HUD with sliders ([how to use it](#hud-size)).

The FPS-only version did not change (v2).

### What was new in v9 and v2

- **Safe start:** if the game closes because of an error twice in a row, the mod turns off part of itself the next time ([details](#safe-start)).
- **Error notes:** the log tries to record why the game closed, so a problem can be found.
- **Installation check:** a message explains what to do if `FNA3D_orig.dll` is missing or is an old copy of the mod.
- **Lighter on the processor** while it waits for the next picture.

A player reported that the game closes when choosing **Story**. It did not happen on our test PC, and the cause is not known yet, so this version may not fix it. If it happens to you, please [send the log](#troubleshooting).

## What the mod does

The FPS-only version includes just the **Frame rate** row below. It leaves the picture, the fighting area, the menus and the cutscenes as in the original game.

| | Original game | With the mod |
| --- | --- | --- |
| **Levels** | 16:9 picture | The camera opens to the sides and fills the screen |
| **Fighting area** | Stops at the 16:9 edges | You can walk to the real edge of the screen, and enemies come in from there |
| **Missing scenery** | Not visible in 16:9 | Gaps past the end of a level are filled with sharp scenery, behind the characters |
| **Menus** | 16:9 | Backgrounds cover the screen; text and buttons keep their size |
| **Cutscenes** | 16:9 | The whole video is shown with nothing cropped, and widens gradually towards the sides |
| **Frame rate** | 60 FPS | Matches your monitor in levels (144 Hz = 144 FPS); menus stay at 60 |

**Game speed does not change.** Combat and physics still run at 60 steps per second, as the game was designed. The mod draws extra pictures between those steps, so characters, enemies, objects and the camera move more smoothly.

**What it does not do:** it does not create new animation drawings, so the hand-drawn poses change at the original pace. It never edits `SOR4.exe`: all changes are made in memory while the game runs.

## Install

You need the Steam version on Windows.

1. **Close the game and open its folder.** In Steam, right-click Streets of Rage 4, choose **Manage > Browse local files**, then open the `x64` folder.
2. **Rename the game's file** `FNA3D.dll` to `FNA3D_orig.dll`. Do not delete it: the mod needs it.
3. **Download the mod's `FNA3D.dll`** for [your screen](#%EF%B8%8F-download-choose-your-version) and put it in the same `x64` folder.
4. **Start the game from Steam** and choose your monitor's resolution in the options.

The folder should now look like this:

```
Streets of Rage 4\x64\
  SOR4.exe          the game, unchanged
  FNA3D.dll         the mod
  FNA3D_orig.dll    the game's own file, renamed (738 KB)
```

**Did it work?** After starting the game once, open the log in the `x64` folder:

| Version | Log file | It should contain |
| --- | --- | --- |
| Ultrawide | `ultrawide.log` | `OK: ultrawide fix v11 applied` |
| FPS only | `unlockfps.log` | `OK: unlock fps v2 (16:9) applied` |

For more than 60 FPS, the monitor must be set above 60 Hz in Windows: **Settings > System > Display > Advanced display**.

**Updating or switching versions?** Close the game and replace only the mod's `FNA3D.dll`. Leave `FNA3D_orig.dll` as it is.

## Options

| What you want | How |
| --- | --- |
| Switch between 60 FPS and unlocked while playing | Press **F8** |
| Always stay at 60 FPS | Create an empty file named `fps60.txt` in `x64` |
| Keep the original 16:9 fighting area for online play (ultrawide version only) | Create an empty file named `ultrawide_online.txt` in `x64` |

Restart the game after creating or deleting one of these files. Windows may hide the `.txt` ending, so check that the name is not `fps60.txt.txt`.

### HUD size

For the ultrawide version, v11 or later.

1. **[Download HUD-Size.exe](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/HUD-Size.exe)** and put it in the `x64` folder, next to the mod's `FNA3D.dll`.
2. Open it and move the sliders. **Size** goes from 50% to 200% (100% is the original size). **Position** goes from near the centre (0%) to the edges of the screen (100%).
3. The change shows at once in a level, even with the game open: use Alt+Tab to switch between them.

It changes the health bars, hit counter, boss bar and other parts of the HUD in levels. Menus keep their size. The program only writes the file `hud_size.txt`; delete that file to go back to 100%. With two or more players, large sizes can make the bars overlap. Windows may warn about the program because it has no paid signature.

### Safe start

The mod counts how many times in a row the game closed because of an error, in the file `mod_safe.txt` in `x64`:

| Errors in a row | Ultrawide version | FPS-only version |
| --- | --- | --- |
| 2 | High FPS off | Mod off |
| 4 | Side filling off too | Mod off |
| 6 | Mod off | Mod off |

To turn everything back on, close the game and delete `mod_safe.txt`. Some kinds of closing cannot be detected and are not counted.

### Playing online

In the ultrawide version, the wider fighting area can desync a match with someone who does not use the same mod and the same screen ratio. Create `ultrawide_online.txt` before playing online. The picture stays ultrawide, and only the gameplay limits go back to 16:9.

## Uninstall

1. Close the game.
2. In `x64`, delete the mod's `FNA3D.dll`.
3. Rename `FNA3D_orig.dll` back to `FNA3D.dll`.

You can also delete the log and the `.txt` files you created.

## Troubleshooting

- **The game closes by itself (for example, in Story):** [open an issue](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/issues) with `ultrawide.log` or `unlockfps.log` from `x64`, your resolution and refresh rate. Save the log before starting the game again, because each start replaces it. You can also try the `fps60.txt` option.
- **High FPS stopped working by itself:** look for `SAFE START` in the log and see [Safe start](#safe-start).
- **The game does not start:** check that both `FNA3D.dll` and `FNA3D_orig.dll` are in `x64`. If it still fails, uninstall the mod and [open an issue](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/issues).
- **The mod vanished after an update or a file check:** Steam put the original `FNA3D.dll` back. Delete the old `FNA3D_orig.dll` and repeat the install.
- **The log says "unknown game version":** your game is a different version from the one the mod was made for. The mod turns itself off and the game runs as normal.
- **The log says "renderer is not D3D11":** the picture is still wide, but the empty sides are not filled.
- **Windows or the antivirus warns about the file:** the DLL has no paid digital signature and changes the game in memory, which some antivirus programs distrust. The full source is in [src](src), and the checksums are here: [ultrawide](download/SHA256SUMS.txt), [FPS only](download/fps-only/SHA256SUMS.txt).
- **The health bar and interface are huge:** update to v11 or later, or choose a smaller size with [HUD Size](#hud-size). If it still happens, send the log and a screenshot.
- **Something looks wrong:** open an issue with a screenshot, the level, your resolution and refresh rate, and the log file.

## Known limits

- In small arenas, mostly at 32:9, the area past the end of the level has no floor, so you cannot walk there.
- Where a lot of scenery is missing, some repetition may show.
- In cutscenes, anything close to the sides looks wider, up to about twice at the very edge in 21:9. At 32:9 the outer ends are filled with a darkened reflection.
- Smoothing can delay the picture by about 2 hundredths of a second.

## For developers

Players do not need this part. The DLL stands in for the game's graphics library, passes its calls on to `FNA3D_orig.dll` and patches the game code in memory. It checks the expected bytes first and changes nothing if they differ.

Build it with mingw-w64 by running `src/build.sh` (ultrawide) or `src/fps-only/build.sh` (FPS only).

- `src/uw.c`: loading, version check and patches.
- `src/hooks.c`: camera and gameplay limits.
- `src/fill.c`: side filling, menus and cutscenes (Direct3D 11).
- `src/fps.c`: frame pacing and movement smoothing.
- `src/crash.c`: error protection and error notes.
- `src/hud-size`: the HUD Size program.
- `src/fps-only`: the source of the FPS-only version.

## Credits

Streets of Rage 4 was created by Dotemu, Lizardcube and Guard Crush Games. Streets of Rage is a SEGA series. All rights belong to their owners. This is an unofficial fan mod, not affiliated with or endorsed by any of them, and you need your own copy of the game. The repository contains no game files, and the cover is original art made for the mod.
