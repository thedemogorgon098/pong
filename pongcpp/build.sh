#!/usr/bin/env bash
# ──────────────────────────────────────────────────────────
#  GhostPong — build script  (Linux / macOS)
#  Usage:  chmod +x build.sh && ./build.sh
# ──────────────────────────────────────────────────────────
set -e

echo "═══════════════════════════════════════"
echo "   GhostPong Build Script"
echo "═══════════════════════════════════════"

# ── Install SFML if missing ──────────────────────────────
if ! pkg-config --exists sfml-all 2>/dev/null; then
    echo "► SFML not found. Installing..."

    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        if command -v apt-get &>/dev/null; then
            sudo apt-get install -y libsfml-dev cmake build-essential
        elif command -v dnf &>/dev/null; then
            sudo dnf install -y SFML-devel cmake gcc-c++
        elif command -v pacman &>/dev/null; then
            sudo pacman -S --noconfirm sfml cmake base-devel
        else
            echo "✗ Unknown package manager. Install SFML manually."
            echo "  https://www.sfml-dev.org/download.php"
            exit 1
        fi

    elif [[ "$OSTYPE" == "darwin"* ]]; then
        if command -v brew &>/dev/null; then
            brew install sfml cmake
        else
            echo "✗ Homebrew not found."
            echo "  Install Homebrew: https://brew.sh"
            echo "  Then run: brew install sfml cmake"
            exit 1
        fi
    fi
else
    echo "✓ SFML found: $(pkg-config --modversion sfml-all 2>/dev/null || echo 'ok')"
fi

# ── CMake build ─────────────────────────────────────────
echo ""
echo "► Configuring with CMake..."
cmake -B build -DCMAKE_BUILD_TYPE=Release

echo ""
echo "► Compiling..."
cmake --build build --config Release -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

echo ""
echo "═══════════════════════════════════════"
echo "   ✓ Build complete!"
echo "   Run: ./build/ghostpong"
echo "═══════════════════════════════════════"
