#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "game.h"
#include "server_printer.h"


class GameManager {
    std::mutex mutex;
    std::map<std::string, Game> games;
    ServerPrinter& printer;

public:
    explicit GameManager(ServerPrinter& printer);

    // Crea una partida, tira un error si ya existe una partida con el mismo nombre
    void create_game(const std::string& name, uint8_t required_players);

    // Permite a un cliente unirse a la partida. Tira error si no se encuentra una partida con
    // ese nombre
    void join_game(const std::string& name);

    // Devuelve un vector de los juegos disponibles ordenado por orden alfabetico
    std::vector<Game> list_games();

    // Deshabilito copia
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;
};


#endif
