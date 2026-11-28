#include "local_games.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

#include <nlohmann/json.hpp>

#include "../../common/resources_path.h"

namespace {

bool same_game(const SavedGameQuery& a, const SavedGameQuery& b) {
    return a.inv_code == b.inv_code && a.player_name == b.player_name;
}

}  // namespace

LocalGames::LocalGames(std::string ruta): ruta(std::move(ruta)) {}

std::vector<SavedGameQuery> LocalGames::load() const {
    std::vector<SavedGameQuery> partidas;
    std::ifstream archivo(ruta);
    if (ruta.empty() || !archivo) {
        return partidas;  // Todavía no entré a ninguna.
    }
    try {
        const nlohmann::json json = nlohmann::json::parse(archivo);
        const nlohmann::json& lista = json.at("partidas");
        std::transform(lista.begin(), lista.end(), std::back_inserter(partidas),
                       [](const nlohmann::json& partida) {
                           return SavedGameQuery{partida.at("codigo").get<std::string>(),
                                                 partida.at("personaje").get<std::string>()};
                       });
    } catch (const nlohmann::json::exception&) {
        std::cerr << "No se pudo leer " << ruta << ": se empieza de cero" << std::endl;
        partidas.clear();
    }
    return partidas;
}

void LocalGames::save(const std::vector<SavedGameQuery>& partidas) const {
    if (ruta.empty()) {
        return;
    }
    nlohmann::json lista = nlohmann::json::array();
    std::transform(partidas.begin(), partidas.end(), std::back_inserter(lista),
                   [](const SavedGameQuery& partida) {
                       return nlohmann::json{{"codigo", partida.inv_code},
                                             {"personaje", partida.player_name}};
                   });
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(ruta).parent_path(), error);
    std::ofstream archivo(ruta);
    archivo << nlohmann::json{{"partidas", lista}}.dump(4) << "\n";
    if (!archivo) {
        std::cerr << "No se pudieron guardar las partidas en " << ruta << std::endl;
    }
}

void LocalGames::remember(const SavedGameQuery& partida) const {
    std::vector<SavedGameQuery> partidas = load();
    partidas.erase(std::remove_if(partidas.begin(), partidas.end(),
                                  [&partida](const SavedGameQuery& otra) {
                                      return same_game(otra, partida);
                                  }),
                   partidas.end());
    partidas.insert(partidas.begin(), partida);
    save(partidas);
}

void LocalGames::keep_only(const std::vector<SavedGameInfo>& existentes) const {
    std::vector<SavedGameQuery> partidas = load();
    partidas.erase(std::remove_if(partidas.begin(), partidas.end(),
                                  [&existentes](const SavedGameQuery& partida) {
                                      return std::none_of(
                                              existentes.begin(), existentes.end(),
                                              [&partida](const SavedGameInfo& existente) {
                                                  return same_game(
                                                          partida,
                                                          SavedGameQuery{existente.inv_code,
                                                                         existente.player_name});
                                              });
                                  }),
                   partidas.end());
    save(partidas);
}

std::string local_games_file() {
    const std::string carpeta = user_config_dir();
    return carpeta.empty() ? "" : carpeta + "partidas.json";
}
