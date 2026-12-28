# Dragon's Dogma: Dark Arisen VR

Dragon's Dogma: Dark Arisen VR mod with native stereo rendering and DLSS / DXVK support, for the Steam and GOG releases.

- Full native stereo (each eye rendered from its own camera) with head tracking around the game's third-person view
- First person view (F4, or hold the right stick click): eye at the character's eyes, own body visible, bow reticle at
  the arrow's landing point
- World scale: launcher slider and in-game VR menu (Insert, or a double click of the right stick); automatic recentring at start
- NVIDIA DLSS / DLAA through a 64-bit helper process (the game itself is 32-bit)
- Optional DXVK (Vulkan) with a "Building shader cache" notice in the headset
- Extended draw distance: Game Default, 2X (performance impact), 3X (extreme performance impact)
- HUD on a comfortable panel; quest markers, pawn names and enemy bars placed in the world; larger NPC dialogue,
  raised stereo cutscene subtitles, white bow reticle
- Optional effects: sun shafts, lens flare; reduced sun glare (made from your own game files)
- Launcher: finds Steam / GOG installs, installs / updates / uninstalls, settings, desktop shortcut

## Install

1. Download the release zip and unpack it.
2. Connect your headset to your PC (Virtual Desktop, SteamVR, Meta Quest Link...).
3. Run `DragonsDogmaVR-Launcher_<version>.exe` and click the green button. It installs the mod, puts the game's settings right
   and starts the game. Then put your headset on.

See the README in the zip for the manual install.

### Start-up check (0.8.7)

Before the game opens, the mod looks for what would keep VR from working: the game's settings, missing mod files, the 32-bit OpenXR
runtime, and OpenXR add-ons of other programs. A message says what it found and what to do, and can fix most of it in the same start.
The game's `config.ini` is backed up once as `config_before_vr_mod.ini`. For VR the game needs V-Sync off, windowed mode, a variable
frame rate and View Range at Farthest.

## Building

Toolchain: [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686 for the mod and launcher, x86_64 for the DLSS helper).

```
TC=$HOME/llvm-mingw/bin sh mod/build.sh                         # mod/build/d3d9.dll
TC=$HOME/llvm-mingw/bin NGX=$HOME/DLSS sh mod/build.sh          # + mod/build/ddda_vr_dlss64.exe (NVIDIA DLSS SDK)
```

The launcher embeds the mod files. Put them in `launcher/payload/` first: `d3d9.dll`, `ddda_vr_dlss64.exe`, `nvngx_dlss.dll`
(from the NVIDIA DLSS SDK), `openxr_loader.dll` (Khronos OpenXR SDK), `d3d9_dxvk.dll` (DXVK 32-bit `d3d9.dll`, renamed),
`dxvk_license.txt` (DXVK's LICENSE); `ddda_vr.ini` is already there. Then:

```
TC=$HOME/llvm-mingw/bin sh launcher/build.sh                    # launcher/build/DragonsDogmaVR-Launcher.exe
```

`tools/pack_payload.py` (run by the build) packs the payload as LZMA. `mod/tools/make_noglow2.py` builds the glare-fix archive
from a game's `nativePC/rom/bbsrpg_core.arc` (the launcher does the same in C++ on install).

## Licence

GPL-3.0 (see `LICENSE`). Third-party components: see `THIRD_PARTY_NOTICES.md`.

The DLSS helper program comes with an additional permission to link it with NVIDIA's DLSS SDK (see `LICENSE-NVIDIA-EXCEPTION.md`).
NVIDIA's `nvngx_dlss.dll` is proprietary NVIDIA software, **not** covered by the GPL; it is redistributed only inside the releases,
under the NVIDIA RTX SDKs License (copy: `docs/NVIDIA-RTX-SDKs-License.txt`).

Unofficial fan mod, not affiliated with or endorsed by CAPCOM. Dragon's Dogma is a trademark of CAPCOM.
No game files are included in this repository or in the release.
