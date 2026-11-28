#include "game_storage.h"

#include <filesystem>
#include <fstream>

#include "server/server_error.h"

#include "game_serialize.h"

void GameStorage::save(const MatchSaveData& data, const std::string& path) {
    const std::string temp_path = path + ".tmp";
    std::ofstream file(temp_path);
    if (!file.is_open()) {
        throw SaveFileError("No se pudo abrir la ruta " + temp_path);
    }
    file << GameSerializer::match_to_json(data);
    file.close();
    if (file.fail()) {
        throw SaveFileError("Error al escribir la ruta " + path);
    }
    std::filesystem::rename(temp_path, path);
}

MatchSaveData GameStorage::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw SaveFileError("No se pudo abrir la ruta " + path);
    }
    const nlohmann::json json = nlohmann::json::parse(file);
    return GameSerializer::match_from_json(json);
}
