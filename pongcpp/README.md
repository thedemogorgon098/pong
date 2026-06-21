# 👻 GhostPong

A minimal, two-player Pong game written in **C++17** with **SFML 2.x**.  
No AI, no fluff — just two humans, two paddles, one ball.

```
┌─────────────────────────────────────────┐
│             First to 7 wins             │
│   [4]          GHOSTPONG          [2]   │
│                                         │
│  ▌                  :                ▌  │
│  ▌                  :          ●     ▌  │
│  ▌                  :                ▌  │
└─────────────────────────────────────────┘
```

---

## Controls

| Action          | Player 1     | Player 2        |
|-----------------|--------------|-----------------|
| Move Up         | `W`          | `↑` Arrow       |
| Move Down       | `S`          | `↓` Arrow       |
| Pause / Resume  | `P`          | `P`             |
| Restart         | `R`          | `R`             |
| Quit            | `ESC`        | `ESC`           |
| Start game      | `SPACE` / `ENTER` | —          |

---

## Features

- **60 → 240 fps** cap with VSync — buttery smooth, near-zero input lag
- **Ball acceleration** — every paddle hit increases speed (capped at 820 px/s)
- **Spin physics** — paddle movement imparts curve to the ball
- **Particle effects** — burst on every hit and score
- **Ball trail** — motion blur effect
- **Procedural audio** — paddle hit, wall bounce, score, and victory sounds generated at runtime (no audio files needed)
- **Countdown timer** — 3–2–1–GO! before each serve
- **Score glow** — score badge pulses on each point
- **First to 7** wins (configurable via `WIN_SCORE` constant)

---

## Building

### Linux

```bash
# Ubuntu / Debian
sudo apt-get install libsfml-dev cmake build-essential

# Arch
sudo pacman -S sfml cmake base-devel

# Fedora
sudo dnf install SFML-devel cmake gcc-c++

# Build
chmod +x build.sh
./build.sh

# Run
./build/ghostpong
```

### macOS

```bash
brew install sfml cmake
chmod +x build.sh
./build.sh
./build/ghostpong
```

### Windows

**Option A — MSYS2 (easiest):**
1. Install [MSYS2](https://www.msys2.org/)
2. Open MSYS2 MinGW64 terminal:
   ```bash
   pacman -S mingw-w64-x86_64-sfml mingw-w64-x86_64-cmake mingw-w64-x86_64-gcc
   ```
3. Add `C:\msys64\mingw64\bin` to your system PATH
4. Double-click `build.bat`
5. Run `build\ghostpong.exe`

**Option B — Visual Studio:**
1. Download SFML from https://www.sfml-dev.org/download.php
2. Extract to e.g. `C:\SFML`
3. In `build.bat`, add `-DSFML_DIR="C:/SFML/lib/cmake/SFML"` to the cmake command
4. Run `build.bat`

### Manual compile (no CMake)

```bash
# Linux
g++ -std=c++17 -O2 -o ghostpong src/main.cpp \
    $(pkg-config --cflags --libs sfml-graphics sfml-window sfml-audio sfml-system)

# macOS (Homebrew)
g++ -std=c++17 -O2 -o ghostpong src/main.cpp \
    -I/opt/homebrew/include \
    -L/opt/homebrew/lib \
    -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
```

---

## Project Structure

```
pongcpp/
├── src/
│   └── main.cpp        ← Entire game (~650 lines, self-contained)
├── CMakeLists.txt      ← CMake build definition
├── build.sh            ← Linux/macOS one-click build
├── build.bat           ← Windows one-click build
└── README.md
```

### Code Architecture (`main.cpp`)

| Section | What it does |
|---------|-------------|
| **Constants** | Window size, paddle/ball physics, colours |
| **`makeTone()`** | Generates PCM audio samples for sound effects at runtime |
| **`Particle` struct** | Lightweight particle for hit/score effects |
| **`Paddle` / `Ball` structs** | Game object state (position, velocity, score) |
| **`initPeer()` / `resetBall()`** | Setup helpers |
| **`checkPaddle()`** | AABB collision + spin + speed-up logic |
| **Game loop** | Event → Update → Draw, capped at 240 fps |
| **State machine** | `Intro → Playing ↔ Paused → PointFlash → GameOver` |

---

## Tuning

All game-feel constants are at the top of `main.cpp`:

```cpp
constexpr float PADDLE_SPEE     = 460.f;   // paddle speed (px/s)
constexpr float BALL_SPEED_INIT = 380.f;   // starting ball speed
constexpr float BALL_SPEED_MAX  = 820.f;   // max ball speed after rallying
constexpr float BALL_ACCEL      = 28.f;    // speed added per paddle bounce
constexpr int   WIN_SCORE       = 7;       // points to win
```

---

## Requirements

| Requirement | Version |
|-------------|---------|
| C++ compiler | GCC 9+ / Clang 10+ / MSVC 2019+ |
| CMake | 3.16+ |
| SFML | 2.5+ |

---

## License

MIT — do whatever you want.
