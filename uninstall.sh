#!/usr/bin/env bash
# Desinstalador de Stardew Taller: borra lo que copió install.sh.
#   - binarios en ~/.local/bin
#   - assets en ~/.local/share/stardew-taller/ (incluye los mapas guardados con el editor)
#   - configuración en ~/.config/stardew-taller/
# No desinstala los paquetes del sistema (apt).
#
# Uso: ./uninstall.sh [--conservar-config]
#   --conservar-config: no borra ~/.config/stardew-taller/ (por si fue editada).
set -euo pipefail

readonly PROJECT_NAME="stardew-taller"
readonly BIN_DIR="$HOME/.local/bin"
readonly DATA_DIR="$HOME/.local/share/$PROJECT_NAME"
readonly CONFIG_DIR="$HOME/.config/$PROJECT_NAME"

keep_config=false
if [[ "${1:-}" == "--conservar-config" ]]; then
    keep_config=true
fi

echo "==> Borrando binarios"
rm -f "$BIN_DIR/taller_server" "$BIN_DIR/taller_client" "$BIN_DIR/taller_editor"

echo "==> Borrando assets y mapas"
rm -rf "$DATA_DIR"

if [[ "$keep_config" == false ]]; then
    echo "==> Borrando configuración"
    rm -rf "$CONFIG_DIR"
else
    echo "==> Se conserva la configuración en $CONFIG_DIR"
fi

echo "Listo: $PROJECT_NAME desinstalado."
