#include "resources_path.h"

#include <cstdlib>
#include <filesystem>
#include <stdexcept>

#ifndef GAME_NAME
#error "CMake tiene que definir GAME_NAME (el nombre de la carpeta de instalación)"
#endif
#ifndef DEV_RESOURCES_DIR
#error "CMake tiene que definir DEV_RESOURCES_DIR (client/resources/ del repo)"
#endif

std::string resources_path() {
    const char* home = std::getenv("HOME");
    if (home) {
        const std::string instalada = std::string(home) + "/.local/share/" + GAME_NAME + "/";
        if (std::filesystem::is_directory(instalada)) {
            return instalada;
        }
    }
    return DEV_RESOURCES_DIR;
}

std::string resource(const std::string& relativa) {
    const std::string ruta = resources_path() + relativa;
    if (!std::filesystem::is_regular_file(ruta)) {
        throw std::runtime_error("No se encontró el asset: " + ruta);
    }
    return ruta;
}
