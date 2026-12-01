#!/usr/bin/env bash
# Instalador de Stardew Taller (Ubuntu / Xubuntu 24.04).
#  1. Instala las dependencias del sistema (apt). SDL, json, toml++ y gtest las baja CMake.
#  2. Compila el proyecto.
#  3. Corre los tests unitarios: si alguno falla, no se instala.
#  4. Instala solo lo del juego: binarios en ~/.local/bin, assets en
#     ~/.local/share/stardew-taller/ y configuración en ~/.config/stardew-taller/.
#
# Uso: ./install.sh [--sin-dependencias]   (--sin-dependencias: no instala los paquetes de apt)
set -euo pipefail  # ante cualquier error, se corta

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT_DIR/.build_tmp"

if [[ "${1:-}" != "--sin-dependencias" ]]; then
    echo "==> Instalando dependencias"
    sudo apt-get update
    sudo apt-get install -y \
        build-essential cmake git pkg-config qt6-base-dev libgl1-mesa-dev \
        libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev \
        libxinerama-dev libxkbcommon-dev libwayland-dev libasound2-dev libpulse-dev \
        libfreetype-dev libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev \
        fluidsynth libwavpack1 libwavpack-dev wavpack
fi

echo "==> Compilando"
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "==> Corriendo los tests"
"$BUILD_DIR/taller_tests"

echo "==> Instalando"
cmake --install "$BUILD_DIR" --component game

echo "Listo: binarios en ~/.local/bin, assets en ~/.local/share/stardew-taller/,"
echo "configuración en ~/.config/stardew-taller/."
