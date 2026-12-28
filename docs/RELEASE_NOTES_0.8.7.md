# Dragon's Dogma: Dark Arisen VR 0.8.7

**One click to play.** The green button is now big and right at the top of the launcher. It finds what would keep VR from working, puts it right and starts the game by itself.

**New**
- A check before the game opens, from the launcher or from Steam. It looks at the game's settings, the VR mod's files and your PC's VR setup. If something is wrong, a message says what it is and what to do, step by step. "Fix and start the game" does the rest: you don't have to press Play again.
- If your headset isn't connected yet, the game tells you what to do and goes into VR by itself once the headset is found.
- The launcher notices missing, damaged or outdated mod files and repairs them.
- If Steam isn't running, the launcher starts it together with the game.

**Fixed**
- A yellow and pink picture on the HUD panel, with the real HUD in the wrong place. The likely cause is another program, such as a frame rate counter, drawing on top of the game.
- PCs where the OpenXR program is only set up for 64-bit games: the matching 32-bit one is now found and used for this game.
- OpenXR add-ons of other programs that are broken or crash the game can be turned off for Dragon's Dogma only. ReShade's is always off.
- DLSS didn't work after a manual install of 0.8.6: `nvngx_dlss.dll` was missing from the zip's `manual_install` folder. It's back.
- When DLSS can't start, the log now gives the real reason.

**Updating:** open the new launcher and click the green button. Your settings are kept.

Steam and GOG. Mod build 158. The zip holds `DragonsDogmaVR-Launcher_0.8.7.exe`, `manual_install/`, `licenses/` and `README.txt`.
