#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "common/messages/events.h"
#include "common/messages/lobby.h"
#include "common/messages/types.h"
#include "server/config/game_config.h"

#include "server/match/match.h"

class GameManager {
    std::mutex mutex;
    std::map<std::string, std::unique_ptr<Match>> matches;
    const uint8_t max_players;
    // Los valores de server.toml, para cada partida nueva.
    const GameConfig config;

    static std::string generate_code();
    // La partida `query` si está guardada en disco y tiene ese personaje.
    static std::optional<SavedGameInfo> find_in_saves(const SavedGameQuery& query);

public:
    explicit GameManager(uint8_t max_players, const GameConfig& config = GameConfig{});

    // Los mapas con los que se puede crear una partida
    std::vector<std::string> list_maps() const;

    // De las partidas que el cliente tiene anotadas (código y personaje), las que
    // siguen existiendo: abiertas en el server o guardadas en disco, y con ese
    // personaje. En el mismo orden; las demás no vienen.
    std::vector<SavedGameInfo> list_saved_games(const std::vector<SavedGameQuery>& queries);

    // Crea una partida con un código de invitación nuevo y une al cliente.
    // Lanza InvalidNameLenError si el nombre de la partida está vacío.
    JoinResult create_game(const std::string& game_name, const std::string& player_name,
                           HairstyleId hairstyle, const std::string& map_name,
                           Queue<ServerMessage>& event_queue);

    // Une al cliente a la partida y registra su cola de eventos.
    // Lanza error si no fue posible unirse a la partida (no existe o ya esta llena)
    JoinResult join_game(const std::string& code, const std::string& player_name,
                         HairstyleId hairstyle, Queue<ServerMessage>& event_queue);

    // Frena y joinea todas las partidas. Se llama al cerrar el server.
    void stop_all();

    ~GameManager();

    // Deshabilito copia
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;
};

#endif
