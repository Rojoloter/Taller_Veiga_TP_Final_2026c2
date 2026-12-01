#include "resources_path.h"

#include <cstdlib>
#include <filesystem>
#include <stdexcept>

#ifndef GAME_NAME
#error "CMake tiene que definir GAME_NAME (el nombre de la carpeta de instalación)"
#endif
#ifndef DEV_ASSETS_DIR
#error "CMake tiene que definir DEV_ASSETS_DIR (assets/ del repo)"
#endif
#ifndef DEV_CONFIG_DIR
#error "CMake tiene que definir DEV_CONFIG_DIR (config/ del repo)"
#endif

std::string resources_path() {
    const char* home = std::getenv("HOME");
    if (home) {
        const std::string instalada = std::string(home) + "/.local/share/" + GAME_NAME + "/";
        if (std::filesystem::is_directory(instalada)) {
            return instalada;
        }
    }
    return DEV_ASSETS_DIR;
}

std::string resource(const std::string& relativa) {
    const std::string ruta = resources_path() + relativa;
    if (!std::filesystem::is_regular_file(ruta)) {
        throw std::runtime_error("No se encontró el asset: " + ruta);
    }
    return ruta;
}

std::string user_config_dir() {
    const char* home = std::getenv("HOME");
    if (!home) {
        return "";
    }
    return std::string(home) + "/.config/" + GAME_NAME + "/";
}

std::string config_file(const std::string& nombre) {
    const std::string del_usuario = user_config_dir() + nombre;
    if (!user_config_dir().empty() && std::filesystem::is_regular_file(del_usuario)) {
        return del_usuario;
    }
    const std::string inicial = std::string(DEV_CONFIG_DIR) + nombre;
    if (!std::filesystem::is_regular_file(inicial)) {
        throw std::runtime_error("No se encontró el archivo de configuración: " + nombre);
    }
    return inicial;
}
