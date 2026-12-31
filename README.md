# Cutscene Pause Mod (TotK 1.4.3)

A lightweight native `exlaunch`-compatible (`subsdk9`) code plugin mod for **The Legend of Zelda: Tears of the Kingdom (v1.4.3)** on `totk-pc-recomp` (v0.5.0+).

## Features
- **Pause/Resume on `-` (Minus / Select):** Press `-` during a story cutscene, Memory (pre-rendered movie), or long story dialogue to pause; press `-` again to resume. Zero conflict with `+` (Skip).
- **Subtle Dark Overlay + `"Paused"` Label:** Slightly darkens the screen (~45%) and shows a centered native-font `"Paused"` label while paused.
- **Full Freeze & Audio Sync:**
  - Freezes in-engine cutscenes (actors, animations, camera, EventFlow, timelines, subtitles) via TotK's `PauseMgr` (`PostGamePause`).
  - Freezes all audio (BGM, voice acting, cutscene SFX, ambient) and stops controller rumble via `Custom_SoundPauseAll`.
  - Freezes pre-rendered `.webm` movie cutscenes (Memories / Dragon Tears / FMVs) on the exact displayed frame and shifts subsequent frame PTS timestamps by the elapsed pause duration so video and audio stay in sync on resume.
- **Story Scenes Only:** Excludes short non-story animations like treasure chests, shrine intros/exits, cooking, boss intros/outros, fast travel, and Korok puzzles.
- **Input Lock While Paused:** Suppresses other buttons (`A`, `B`, `X`, `+`, etc.) while paused so you cannot accidentally advance dialogue or skip the cutscene.

## Installation
1. Build and install `subsdk9` to:
   ```
   <totk-pc-recomp>/game/mods/CutscenePause/exefs/subsdk9
   ```
2. Launch `totk-pc-recomp` (or run `./cutscene-pause-mod/rebuild.sh`) to incrementally rebuild with `CutscenePause` enabled.

## Updating (Easy Multi-Device Script)
To install or update this mod (along with `autobuild-vault` and `StaminaWarning`) from GitHub Releases and trigger the `totk-pc-recomp` rebuild automatically, use the standalone updater gist:
**https://gist.github.com/amcolash/c6d4ca4b3956dd363d63b7ef1a181628**

- **Linux / macOS / Steam Deck** (run inside your `<totk-pc-recomp>/` folder):
  ```bash
  curl -fsSLO https://gist.githubusercontent.com/amcolash/c6d4ca4b3956dd363d63b7ef1a181628/raw/update-mods.sh && chmod +x update-mods.sh && ./update-mods.sh
  ```
- **Windows (PowerShell)** (run inside your `<totk-pc-recomp>\` folder):
  ```powershell
  iwr https://gist.githubusercontent.com/amcolash/c6d4ca4b3956dd363d63b7ef1a181628/raw/update-mods.ps1 -OutFile update-mods.ps1; powershell -ExecutionPolicy Bypass -File .\update-mods.ps1
  ```

## Building
```bash
./cutscene-pause-mod/build.sh
# or build + headless incremental totk-pc-recomp rebuild:
./cutscene-pause-mod/rebuild.sh
```
