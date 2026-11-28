#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "config/game_config.h"

#include "match.h"

class GameManager {
    std::mutex mutex;
    std::map<std::string, std::unique_ptr<Match>> matches;
    const uint8_t max_players;
    // Los valores de server.toml, para cada partida nueva.
    const GameConfig config;

    static std::string generate_code();

public:
    explicit GameManager(uint8_t max_players, const GameConfig& config = GameConfig{});

    // Los mapas con los que se puede crear una partida
    std::vector<std::string> list_maps() const;

    // Lista los personajes guardados en disco, ordenados por partida y nombre.
    std::vector<SavedGameInfo> list_saved_games() const;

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
