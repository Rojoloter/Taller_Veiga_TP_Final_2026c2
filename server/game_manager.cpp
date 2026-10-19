#include "game_manager.h"

#include <utility>

#include "server_error.h"

void GameManager::create_game(const std::string& name, uint8_t max_players) {
    std::lock_guard<std::mutex> lock(mutex);
    if (matches.count(name) > 0) {
        throw GameAlreadyExistsError();
    }
    auto match = std::make_unique<Match>(name, max_players);
    match->start();
    matches.emplace(name, std::move(match));
}

JoinResult GameManager::join_game(const std::string& name, Queue<ServerMessage>& event_queue) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = matches.find(name);
    if (it == matches.end()) {
        throw GameNotFoundError();
    }
    return it->second->add_player(event_queue);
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

GameManager::~GameManager() {
    stop_all();
}
