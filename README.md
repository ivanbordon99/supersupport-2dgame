# SuperSupport 2D

2D Hi-Bit pixel-art support desk & life simulator written in Modern C++26 (`X11` + `OpenGL`, with native `Win32` / `WGL` support).

![In-Game House Edit Mode](docs/images/edit_mode_overview.png)

## Features
- **Four Support Companies**: **FoodNow**, **HealthHere**, **GuardNow**, and **Vehicle Now** with custom pixel-art logos and dispatch scenarios.
- **Game Modes**: **Story Mode** (Laura, Kevin, Sergi), **Free Mode** (customizable agent, vertical, demand, shift duration, SLA, workdays), and **Creation Mode** (home design & custom support scenarios).
- **In-Game House Edit & Build Mode**:
  - Office-folder sidebar with **`CONSTRUIR` (`Estr.`, `Tapiz`, `Suelo`)** and **`AMOBLAR`** tabs.
  - **15 Floor Tiles**, **15 Wallpapers**, **3 Windows**, **3 Doors**, **3D Fireplace**, **Archway**, **Half-Wall**, and **Columns** integrated into the GPU texture atlas.
  - **Isometric Collision & Front-to-Back Detection**: Diagonal 3D footprint validation prevents overlapping floor edges, locks front perimeter walls, and highlights invalid/blocked placements or wall-mounted ghosts in red.
  - **Bottom Editing Dock & Shortcuts**: Move (`M`), Drag/Pan (`H`), Rotate (`R`), Duplicate (`Ctrl+D`), Delete (`Del`), Undo (`Ctrl+Z`), Redo (`Ctrl+Y`), Zoom (`-` / `+` / Wheel), and `Ctrl+5` 3D isometric bounds & edges overlay.
- **Integrated Dev Tools**:
  - **Place Builder** (`./bin/place_builder`): Standalone Sims-style room editor with XDND sprite drop and atomic saves.
  - **Sounder** (`./bin/sounder`): Lightweight 4.5-channel chiptune/ambient step sequencer (`miniaudio`) with base/primary/secondary tracks and full-song arrangement.
  - **Story Editor** (`./bin/story_editor`): Visual dialogue node & workflow graph editor.
- **PC Desktop & LoG Clock-In**: Turn on your PC, clock in/out with **LoG**, monitor the workday clock & weekly calendar, and toggle **Online / Offline** in SuperSupport.
- **Offline AI Chat & Live Phone Calls**: Local `llama.cpp` (`Qwen2.5-0.5B-Instruct`) chat responses, simulated phone calls, Spanish TTS (`espeak-ng` + `sox`), and microphone voice capture (`parecord`).
- **Independent Save Slots & Snapshots**: 6 independent save slots supporting both Story Mode and Free Mode snapshots.

## Screenshots

| 3D Isometric Bounds & Collision (`Ctrl+5`) | 3D Fireplace & Floor Alignment |
| :---: | :---: |
| ![Isometric 3D Bounds](docs/images/isometric_bounds_debug.png) | ![Fireplace Detail](docs/images/fireplace_detail.png) |

## Build & Run
```bash
# Without local llama.cpp (uses deterministic contextual AI fallback):
make WITH_LLAMA=0
./bin/pixel_support_desk

# Full build (pixel_support_desk, place_builder, sounder, story_editor):
make -j4
./bin/pixel_support_desk
./bin/place_builder
./bin/sounder
./bin/story_editor
```

---

## Version History / Changelog

### `v0.6.0` — In-Game Edit Mode Overhaul, 3D Collision & Sounder
- **In-Game House Edit Mode**:
  - Added dedicated loading transition and office-folder UI (`CONSTRUIR` / `AMOBLAR`) with 3-column item grid and right-sector viewport clipping (`glScissor`).
  - Added bottom editing toolbar with **Move (`M`)**, **Drag/Pan (`H`)**, **Rotate (`R`)**, **Duplicate (`Ctrl+D`)**, **Delete (`Del`)**, **Undo (`Ctrl+Z`)**, **Redo (`Ctrl+Y`)**, and **Zoom (`-`/`+`)**.
  - Removed build-mode item prices (items are acquired from the City Map Shop) and added continuous supercover interpolation for floor tile drag strokes.
  - Replaced dark checkerboard backdrop with a clean architectural sky-and-ground studio gradient.
- **Isometric Collision, Orientation & `Ctrl+5` Debug Overlay**:
  - Aligned multi-tile footprints (`Bookshelf` `2x1`/`1x2`, `ProDeskPc` `1x2`/`2x1`, `CozyBed` `2x3`/`3x2`) to sprite X/Y axes (`frontFracX = spanU / (spanU + spanV)`).
  - Added floor-footprint collision checks for both furniture and construction items (walls, columns, fireplaces), reddish tint on colliding objects, and red ghost cursor previews for wall-mounted props when not over an existing wall.
  - Locked front perimeter walls in `PlayerHome` so only back and interior walls can be edited.
  - Added `Ctrl+5` 3D diagonal isometric bounds & edges overlay and unified Kahn topological front-to-back sorting for picking and rendering.
- **Content & Tools**:
  - Added **15 floor tile sprites**, **15 wallpaper sprites** (with rectangular wall-panel previews), **3 windows**, **3 doors**, and a sharpened floor-aligned **3D fireplace**.
  - Upgraded modular character sprites (front-facing idle & full-body outfit sheets).
  - Added **Sounder** (`bin/sounder`) 4.5-channel synthesizer/tracker and **Story Editor** (`bin/story_editor`).

### `v0.5.0` — GPU Atlas, Place Builder & Seamless Walls
- Added column sprites, cell alignment, XDND drag-and-drop sprite import, atomic `.tmp`/`.bak` saves, and `GameRendererHome` refactor (`cfb284e`).
- Added seamless isometric GPU wall panels, wallpaper/arch/window integration, and topological Painter's sort (`7e17df2`).
- Added PNG sprite pipeline, Sims-style Place Builder, GPU sprite atlas, and frosted UI (`5fd1653`).

### `v0.4.0` — Cross-Platform & Hi-Bit UI
- Added native Windows (`Win32`/`WGL`/`WinMM`) support and CMake build (`fea36b9`).
- Added full-screen home HUD, SNES globe UI, Hi-Bit sprites, and GPU texel-aware AA renderer (`482be01`).
- Added Terminal Grotesque font, EN/ES localization, and Zita OS dock/LoG icons (`2752b51`).
