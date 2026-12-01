# Dragon's Dogma: Dark Arisen VR 0.8.6

First-person fixes and an in-game VR menu. Steam and GOG. Mod build 157.

## Fixed
- **Head, face and hair in view in first person** while walking or running, with any character (male, female, long hair). The area round the head that is not drawn was built on the head bone's wrong axes, so it lay on its side and one half of the head was never hidden. It now stands upright and reaches further below the head. Which of the head bone's axes points up differs between characters (the default male and custom characters differ); the mod now picks it for each character.
- **First-person eye 9 cm to the right.** The eye now sits in the middle of the head.

## New
- **Bow in first person:** while aiming, only the bow and the arrow on the string are drawn; your body, the quiver and your other weapons are hidden until you lower the bow (your shadow keeps them). The mod finds the bow and the arrow through the player's own weapon slots. The menu also offers "hidden near the eyes" and "shown".
- **VR menu** (Insert, or a double click of the right stick): view, camera left / right, back / forward, down / up and reset, hidden head and hair area (size 1-5, depth below the head), body while aiming a bow, turn the body with your view, head motion smoothing, hide weapons on the back, world scale. Right stick / d-pad / arrows select and change, A / Enter choose, B / Insert close; settings are saved when it closes. While it is open the game does not see the right stick, d-pad, A or B.
- **Gamepad:** hold the right stick click to switch first / third person (was RB + right stick).

## In-game keys
| Key | Action |
| --- | --- |
| F4, or hold the right stick click | first person / third person |
| Insert, or double click the right stick | VR menu |
| Home | DLSS on / off |
| F6 | head tracking / virtual screen |
| F7 | recentre |

## `ddda_vr.ini`
New: `FpEyeSide`, `FpEyeHeight`, `FpEyeForward` (cm), `FpHeadCutSize`, `FpHeadCutDepth`, `FpAimBody`, `FpPadSwitch` (default `RS`; replaces `FpPadButtons`, which is no longer read).

Release zip: `DragonsDogmaVR-Launcher_0.8.6.exe`, `manual_install/`, `licenses/`, `README.txt`.
