#include "game_manager.h"

#include "server_error.h"
#include <string>

GameManager::GameManager(ServerPrinter& printer) : printer(printer) {}

void GameManager::create_game(const std::string& name, const uint8_t required_players) {
    std::lock_guard<std::mutex> lock(mutex);
    if (games.count(name) > 0) {
        throw GameAlreadyExistsError();
    }
    Game new_game = Game(name, required_players);
    games.emplace(name, new_game);
}

void GameManager::join_game(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    if (games.count(name) == 0) {
        throw GameNotFoundError();
    }
    Game& game = games.find(name)->second;
    game.add_player();
    if (game.is_complete()) {
        printer.print("Partida llena " + name + "...");
    }
}

std::vector<Game> GameManager::list_games() {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Game> vector;
    for (const auto& pair : games) {
        vector.push_back(pair.second);
    }
    return vector;
}
