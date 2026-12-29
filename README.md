![Streets of Rage 4 Ultrawide + Unlock FPS: the mod title in a comic-style burst](assets/cover.jpg)

# Streets of Rage 4 Ultrawide + Unlock FPS

**English** | [Português](README.pt-BR.md)

A mod that makes Streets of Rage 4 fill ultrawide screens (21:9, 32:9 and others) and draws one picture per monitor refresh, at the game's original speed.

## ⬇️ [Download the mod (FNA3D.dll)](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/FNA3D.dll)

One 63 KB file for the Steam version on Windows. Then follow the [4-step install](#install).

> **Status:** played on one real PC, on Windows, at 3440x1440 (21:9) and 240 Hz. The levels ran at 240 FPS at normal speed. Other ratios, such as 32:9, and other refresh rates were only checked in simulations outside the game. A full playthrough, online play and Linux/Steam Deck are untested.

## What the mod does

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
3. **[Download the mod's FNA3D.dll](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/FNA3D.dll)** and put it in the same `x64` folder.
4. **Start the game from Steam** and choose your monitor's resolution in the options.

The folder should now look like this:

```
Streets of Rage 4\x64\
  SOR4.exe          the game, unchanged
  FNA3D.dll         the mod (63 KB)
  FNA3D_orig.dll    the game's own file, renamed (738 KB)
```

**Did it work?** Open `ultrawide.log` in the `x64` folder. It should contain `OK: ultrawide fix v8b applied`.

For more than 60 FPS, the monitor must be set above 60 Hz in Windows: **Settings > System > Display > Advanced display**.

## Options

| What you want | How |
| --- | --- |
| Switch between 60 FPS and unlocked while playing | Press **F8** |
| Always stay at 60 FPS | Create an empty file named `fps60.txt` in `x64` |
| Keep the original 16:9 fighting area for online play | Create an empty file named `ultrawide_online.txt` in `x64` |

Restart the game after creating or deleting one of these files. Windows may hide the `.txt` ending, so check that the name is not `fps60.txt.txt`.

### Playing online

The wider fighting area can desync a match with someone who does not use the same mod and the same screen ratio. Create `ultrawide_online.txt` before playing online. The picture stays ultrawide, and only the gameplay limits go back to 16:9.

## Uninstall

1. Close the game.
2. In `x64`, delete the mod's `FNA3D.dll`.
3. Rename `FNA3D_orig.dll` back to `FNA3D.dll`.

You can also delete `ultrawide.log` and the `.txt` files you created.

## Troubleshooting

- **The game does not start:** check that both `FNA3D.dll` and `FNA3D_orig.dll` are in `x64`. If it still fails, uninstall the mod and [open an issue](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/issues).
- **The mod vanished after an update or a file check:** Steam put the original `FNA3D.dll` back. Delete the old `FNA3D_orig.dll` and repeat the install.
- **The log says "unknown game version":** the update changed the game's code. The mod turns itself off and the game runs as normal.
- **The log says "renderer is not D3D11":** the picture is still wide, but the empty sides are not filled.
- **Windows or the antivirus warns about the file:** the DLL has no paid digital signature and changes the game in memory, which some antivirus programs distrust. The full source is in [src](src), and the checksum is in [SHA256SUMS.txt](download/SHA256SUMS.txt).
- **Something looks wrong:** open an issue with a screenshot, the level, your resolution and refresh rate, and `ultrawide.log`.

## Known limits

- In small arenas, mostly at 32:9, the area past the end of the level has no floor, so you cannot walk there.
- Where a lot of scenery is missing, some repetition may show.
- In cutscenes, anything close to the sides looks wider, up to about twice at the very edge in 21:9. At 32:9 the outer ends are filled with a darkened reflection.
- Smoothing can delay the picture by about 2 hundredths of a second.

## For developers

Players do not need this part. The DLL stands in for the game's graphics library, passes its calls on to `FNA3D_orig.dll` and patches the game code in memory. It checks the expected bytes first and changes nothing if they differ.

Build it with mingw-w64 by running `src/build.sh`.

- `src/uw.c`: loading, version check and patches.
- `src/hooks.c`: camera and gameplay limits.
- `src/fill.c`: side filling, menus and cutscenes (Direct3D 11).
- `src/fps.c`: frame pacing and movement smoothing.

## Credits

Streets of Rage 4 was created by Dotemu, Lizardcube and Guard Crush Games. Streets of Rage is a SEGA series. All rights belong to their owners. This is an unofficial fan mod, not affiliated with or endorsed by any of them, and you need your own copy of the game. The repository contains no game files, and the cover is original art made for the mod.
