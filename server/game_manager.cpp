#include "game_manager.h"
#include "persistance/game_storage.h"
#include <algorithm>
#include <filesystem>
#include <random>
#include <string>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include "../common/map_file.h"
#include "../common/resources_path.h"

#include "server_error.h"

namespace {
constexpr int CODE_LENGTH = 6;
// La carpeta de los mapas (los del editor), y el que se usa si no eligen ninguno.
const char* const MAPS_DIR = "Maps";
const char* const DEFAULT_MAP_NAME = "default";

// El archivo de un mapa a partir de su nombre: "default" -> "Maps/default.json".
std::string map_file(const std::string& name) {
    return std::string(MAPS_DIR) + "/" + name + ".json";
}

// Carga el mapa y lo valida. Lanza InvalidMapError si no existe, no se puede
// leer o le falta algo obligatorio.
Map load_valid_map(const std::string& file) {
    Map map = [&file]() {
        try {
            return load_map(resource(file));
        } catch (const std::exception&) {
            throw InvalidMapError();
        }
    }();
    if (!validate(map).empty()) {
        throw InvalidMapError();
    }
    return map;
}
}  // namespace

GameManager::GameManager(uint8_t max_players, const GameConfig& config):
        max_players(max_players), config(config) {}

std::string GameManager::generate_code() {
    static const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::random_device rd;
    std::uniform_int_distribution<size_t> pick(0, alphabet.size() - 1);

    std::string code(CODE_LENGTH, ' ');
    std::generate(code.begin(), code.end(), [&]() { return alphabet[pick(rd)]; });
    return code;
}

std::vector<std::string> GameManager::list_maps() const {
    std::vector<std::string> names;
    std::error_code error;  // sin carpeta de mapas: la lista queda vacía
    // resource() es solo para archivos: la carpeta se arma a mano.
    const std::string carpeta = resources_path() + MAPS_DIR;
    for (const auto& entry: std::filesystem::directory_iterator(carpeta, error)) {
        if (entry.path().extension() != ".json") {
            continue;
        }
        const std::string name = entry.path().stem().string();
        try {
            load_valid_map(map_file(name));
            names.push_back(name);
        } catch (const InvalidMapError&) {
            continue;
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<SavedGameInfo> GameManager::list_saved_games() const {
    std::vector<SavedGameInfo> games;
    const std::filesystem::path directory("saves");
    try {
        if (!std::filesystem::exists(directory)) {
            return games;
        }
        for (const auto& entry: std::filesystem::directory_iterator(directory)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") {
                continue;
            }
            const std::string code = entry.path().stem().string();
            if (code.size() != CODE_LENGTH ||
                code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != std::string::npos) {
                continue;
            }
            try {
                const MatchSaveData data = GameStorage::load(entry.path().string());
                if (data.code != code) {
                    continue;
                }
                for (const auto& character: data.player_ids) {
                    games.push_back(SavedGameInfo{code, data.game.game_name, character.first,
                                                   data.game.config.max_players > 1});
                }
            } catch (const std::exception&) {
                // Un guardado ilegible no impide listar las demás partidas.
                continue;
            }
        }
    } catch (const std::filesystem::filesystem_error&) {
        throw SaveFileError("No se pudieron listar las partidas guardadas");
    }
    std::sort(games.begin(), games.end(), [](const SavedGameInfo& a, const SavedGameInfo& b) {
        return std::tie(a.game_name, a.player_name, a.inv_code) <
               std::tie(b.game_name, b.player_name, b.inv_code);
    });
    return games;
}

JoinResult GameManager::create_game(const std::string& game_name, const std::string& player_name,
                                    HairstyleId hairstyle, const std::string& map_name,
                                    Queue<ServerMessage>& event_queue) {
    if (game_name.empty()) {
        throw InvalidNameLenError();
    }
    // Solo uno de la lista: así el cliente no puede pedir cualquier ruta ("../algo").
    const std::string chosen = map_name.empty() ? DEFAULT_MAP_NAME : map_name;
    const std::vector<std::string> available = list_maps();
    if (std::find(available.begin(), available.end(), chosen) == available.end()) {
        throw InvalidMapError();
    }
    Map map = load_valid_map(map_file(chosen));

    std::lock_guard<std::mutex> lock(mutex);

    std::string code;
    do {
        code = generate_code();
    } while (
    matches.count(code) > 0 || std::filesystem::exists(std::filesystem::path("saves") / (code + ".json"))
    );

    auto match = std::make_unique<Match>(code, game_name, max_players, std::move(map), config);
    JoinResult result = match->add_player(event_queue, player_name, hairstyle);
    match->start();
    matches.emplace(std::move(code), std::move(match));
    return result;
}

JoinResult GameManager::join_game(const std::string& code, const std::string& player_name,
                                  HairstyleId hairstyle, Queue<ServerMessage>& event_queue) {
    if (code.size() != CODE_LENGTH ||
    code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != std::string::npos) {
        throw GameNotFoundError();
    }
    std::lock_guard<std::mutex> lock(mutex);
    const auto existing = matches.find(code);
    if (existing != matches.end()) {
        return existing->second->add_player( event_queue, player_name, hairstyle);
    }
    const std::filesystem::path path = std::filesystem::path("saves") / (code + ".json");
    std::error_code error;
    const bool exists = std::filesystem::exists(path, error);
    if (error) {
        throw SaveFileError("No se pudo chequear el guardado");
    }
    if (!exists) {
        throw GameNotFoundError();
    }
    std::unique_ptr<Match> match;
    try {
        const MatchSaveData data = GameStorage::load(path.string());
        if (data.code != code) {
            throw SaveFileError("El código no coincide con el guardado");
        }
        match = std::make_unique<Match>(data);
    } catch (const std::exception&) {
        throw SaveFileError("No se pudo cargar la partida: ");
    }
    JoinResult result = match->add_player(event_queue, player_name, hairstyle);
    match->start();
    matches.emplace(code, std::move(match));
    return result;
}

void GameManager::stop_all() {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& entry: matches) {
        entry.second->stop();
    }
    for (auto& entry: matches) {
        entry.second->join();
    }
    matches.clear();
}

GameManager::~GameManager() { stop_all(); }
