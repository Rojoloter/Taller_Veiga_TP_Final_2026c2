#ifndef RESOURCES_PATH_H
#define RESOURCES_PATH_H

#include <string>

// Carpeta donde están los assets del juego (imágenes, y más adelante audios),
// terminada en '/'. La usan el cliente y el editor, con Qt o con SDL: los
// assets son archivos comunes.
//
//   1. Si el juego está instalado: ~/.local/share/<GAME_NAME>/ (ahí los copia
//      el instalador, como pide el enunciado).
//   2. Si no: assets/ del repo, para poder correr los programas desde build/
//      mientras se desarrolla, sin instalar.
//
// GAME_NAME y la carpeta del repo los define CMake.
std::string resources_path();

// Ruta completa de un asset, relativa a la carpeta de assets. Lanza
// std::runtime_error si el archivo no existe, para que un asset faltante se
// note enseguida en lugar de dibujarse vacío.
std::string resource(const std::string& relativa);

#endif
