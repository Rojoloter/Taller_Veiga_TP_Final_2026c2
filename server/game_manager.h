#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "match.h"

// Nombre de la partida por defecto. (Provisorio)
inline const std::string DEFAULT_MATCH_NAME = "default";

class GameManager {
    std::mutex mutex;
    std::map<std::string, std::unique_ptr<Match>> matches;

public:
    GameManager() = default;

    // Crea una partida, tira un error si ya existe una partida con el mismo nombre
    void create_game(const std::string& name, uint8_t max_players);

    // Une al cliente a la partida y registra su cola de eventos.
    // Lanza error si no fue posible unirse a la partida (no existe o ya esta llena)
    JoinResult join_game(const std::string& name, Queue<ServerMessage>& event_queue);

    // Frena y joinea todas las partidas. Se llama al cerrar el server.
    void stop_all();

    ~GameManager();

    // Deshabilito copia
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;
};

#endif
