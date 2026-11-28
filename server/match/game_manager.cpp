#include "server/match/game_manager.h"

#include <algorithm>
#include <filesystem>
#include <random>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "common/map/map.h"
#include "common/map/map_file.h"
#include "common/resources_path.h"
#include "server/persistance/game_storage.h"

#include "server/server_error.h"

namespace {
constexpr int CODE_LENGTH = 6;
// La carpeta de los mapas (los del editor), y el que se usa si no eligen ninguno.
const char* const MAPS_DIR = "Maps";
const char* const DEFAULT_MAP_NAME = "default";

// Si es un código de invitación: CODE_LENGTH letras mayúsculas o números.
bool is_valid_code(const std::string& code) {
    return code.size() == static_cast<size_t>(CODE_LENGTH) &&
           code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") == std::string::npos;
}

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

std::vector<SavedGameInfo> GameManager::list_saved_games(
        const std::vector<SavedGameQuery>& queries) {
    std::vector<SavedGameInfo> games;
    std::lock_guard<std::mutex> lock(mutex);
    for (const SavedGameQuery& query: queries) {
        if (!is_valid_code(query.inv_code)) {
            continue;  // Así no se puede pedir cualquier ruta ("../algo").
        }
        // Abierta: puede no tener guardado todavía (no terminó ningún día).
        const auto open = matches.find(query.inv_code);
        const std::optional<SavedGameInfo> info =
                open != matches.end() ? open->second->get_saved_game_info(query.player_name) :
                                        find_in_saves(query);
        if (info) {
            games.push_back(*info);
        }
    }
    return games;
}

std::optional<SavedGameInfo> GameManager::find_in_saves(const SavedGameQuery& query) {
    const std::filesystem::path path = std::filesystem::path("saves") / (query.inv_code + ".json");
    std::error_code error;
    if (!std::filesystem::exists(path, error) || error) {
        return std::nullopt;
    }
    try {
        const MatchSaveData data = GameStorage::load(path.string());
        if (data.code != query.inv_code || data.player_ids.count(query.player_name) == 0) {
            return std::nullopt;
        }
        const auto hairstyle = data.hairstyles.find(query.player_name);
        // Multijugador: si se unió alguien más que el que la creó.
        return SavedGameInfo{
                query.inv_code, data.game.game_name, query.player_name,
                hairstyle == data.hairstyles.end() ? HairstyleId{0} : hairstyle->second,
                data.player_ids.size() > 1};
    } catch (const std::exception&) {
        return std::nullopt;  // Un guardado ilegible es como uno que no existe.
    }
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
    } while (matches.count(code) > 0 ||
             std::filesystem::exists(std::filesystem::path("saves") / (code + ".json")));

    auto match = std::make_unique<Match>(code, game_name, max_players, std::move(map), config);
    JoinResult result = match->add_player(event_queue, player_name, hairstyle);
    match->start();
    matches.emplace(std::move(code), std::move(match));
    return result;
}

JoinResult GameManager::join_game(const std::string& code, const std::string& player_name,
                                  HairstyleId hairstyle, Queue<ServerMessage>& event_queue) {
    if (!is_valid_code(code)) {
        throw GameNotFoundError();
    }
    std::lock_guard<std::mutex> lock(mutex);
    const auto existing = matches.find(code);
    if (existing != matches.end()) {
        return existing->second->add_player(event_queue, player_name, hairstyle);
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
