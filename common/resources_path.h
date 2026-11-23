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

// Ruta de un archivo de configuración (.toml), como los assets:
//
//   1. Si existe en ~/.config/<GAME_NAME>/ (ahí lo copia el instalador, y ahí
//      lo puede editar el jugador), ese.
//   2. Si no: el de config/ del repo, el inicial.
//
// Lanza std::runtime_error si no está en ninguno de los dos lugares.
std::string config_file(const std::string& nombre);

// Carpeta donde se guarda la configuración del jugador, ~/.config/<GAME_NAME>/
// (terminada en '/'). Vacío si no se sabe cuál es el home.
std::string user_config_dir();

#endif
