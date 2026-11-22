# SuperSupport 2D

2D Hi-Bit pixel-art support desk & life simulator written in Modern C++26 (`X11` + `OpenGL`).

## Features
- **Four Support Companies**: **FoodNow**, **HealthHere**, **GuardNow**, and **Vehicle Now** with custom pixel-art logos and dispatch scenarios.
- **Game Modes**: **Story Mode** (Laura, Kevin, Sergi), **Free Mode** (customizable agent, vertical, demand, shift duration, SLA, workdays), and **Creation Mode** (home design & custom support scenarios).
- **Player Home & Edit Mode**: Isometric room with interactive furniture, **Shop** (`Muebles` & `Pisos`), and **Home Edit Mode** to move and place objects with the mouse cursor.
- **PC Desktop & LoG Clock-In**: Turn on your PC, clock in/out with **LoG**, monitor the workday clock & weekly calendar, and toggle **Online / Offline** in SuperSupport.
- **Offline AI Chat & Live Phone Calls**: Local `llama.cpp` (`Qwen2.5-0.5B-Instruct`) chat responses, simulated phone calls with ringtones, bubble notifications, trash-bin close SFX, Spanish TTS (`espeak-ng` + `sox`), and microphone voice capture (`parecord`).
- **Independent Save Slots & Snapshots**: 6 independent save slots supporting both Story Mode and Free Mode snapshots.

## Build & Run
```bash
# Without local llama.cpp (uses deterministic contextual AI fallback):
make WITH_LLAMA=0
./bin/pixel_support_desk

# With third_party/llama.cpp compiled and GGUF model in assets/ai/:
make
make test
./bin/pixel_support_desk
```
